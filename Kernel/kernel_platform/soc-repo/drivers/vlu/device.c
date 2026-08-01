// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
 */
#include "vlu_private.h"
#include <ufs-sec-feature.h>
#include <ufs/ufs.h>
#ifdef VLU_DEBUG
#include <linux/printk.h>
#endif

#define UFS_QUERY_BUFFER_SIZE	\
	(sizeof(struct ufs_sec_vlu_query_data) + QUERY_DESC_MAX_SIZE)

#define VLU_QUERY_DESC_IDN_VENDOR_SPECIFIC_FEATURE_SUPPORT	(0xF0)
#define VLU_QUERY_DESC_IDN_VLU_MAX_ALLOC_UNITS			(0xF7)
#define VLU_QUERY_FLAG_IDN_VLU_EN				(0xFE)
#define VLU_QUERY_ATTR_IDN_CURRENT_OP_REGION0_LENGTH		(0xE4)
#define VLU_QUERY_ATTR_IDN_CURRENT_OP_REGION1_LENGTH		(0xE8)
#define VLU_QUERY_ATTR_IDN_OPERATION_REGION_BOUNDARY		(0xEC)

#define VLU_DESC_PARAM_COMMON					(0xFB)

struct vlu_ufs_work_data {
	struct request_queue *q;
	struct ufs_sec_vlu_query_data *qd;
};

static void workfn(struct work_struct *work)
{
	struct vlu_work *vw = container_of(work, struct vlu_work, work);
	struct vlu_ufs_work_data *data = vw->private;

#ifndef CONFIG_VLU_DEVICE_MOCK_TEST
	vw->ret = ufs_sec_vlu_ctrl(data->q, data->qd);
#else
	vw->ret = vlu_mock_query(data->qd);
#endif
}

static int send_query_cmd(struct block_device *bdev,
		struct ufs_sec_vlu_query_data *qd)
{
	struct vlu_ufs_work_data data = {
		.q = bdev->bd_queue,
		.qd = qd,
	};
	int ret;

	ret = vlu_queue_and_wait_work(&data, workfn);
#ifdef VLU_DEBUG
	if (ret < 0)
		print_hex_dump(KERN_INFO, "vlu: ", DUMP_PREFIX_OFFSET, 16, 1,
				qd, UFS_QUERY_BUFFER_SIZE, false);
#endif
	return ret;
}

static void *prepare_query_data(u32 opcode, u8 idn)
{
	void *p;
	struct ufs_sec_vlu_query_data *qd;

	p = kzalloc(UFS_QUERY_BUFFER_SIZE, GFP_KERNEL);
	if (!p)
		return ERR_PTR(-ENOMEM);

	qd = p;
	qd->opcode = opcode;
	qd->idn = idn;
	qd->buf_size = UFS_QUERY_BUFFER_SIZE;

	return p;
}

static long long query_descriptor(struct block_device *bdev, u8 idn, u32 offset,
		u8 size)
{
	long long ret;
	void *p;

	p = prepare_query_data(UPIU_QUERY_OPCODE_READ_DESC, idn);
	if (IS_ERR(p))
		return PTR_ERR(p);

	ret = send_query_cmd(bdev, p);
	if (ret < 0)
		goto out;

	offset += sizeof(struct ufs_sec_vlu_query_data);
	switch (size) {
	case 1:
		ret = *((u8 *) p + offset);
		break;
	case 4:
		ret = be32_to_cpu(*((u32 *) (p + offset)));
		break;
	default:
		pr_err("%s: unsupported param size %u\n", __func__, size);
		ret = -EINVAL;
		break;
	}
out:
	kfree(p);
	return ret;
}

static int query_flag(struct block_device *bdev, u32 opcode, u8 idn)
{
	void *p;
	int ret;

	p = prepare_query_data(opcode, idn);
	if (IS_ERR(p))
		return PTR_ERR(p);

	ret = send_query_cmd(bdev, p);
	if (ret < 0)
		goto out;


	ret = *((u8 *) (p + sizeof(struct ufs_sec_vlu_query_data))) & 0x1;
out:
	kfree(p);
	return ret;
}

#define query_flag_vlu_en(bdev, opcode)	\
	query_flag(bdev, opcode, VLU_QUERY_FLAG_IDN_VLU_EN)

static int query_attr(struct block_device *bdev, u8 idn, bool write, u32 *valp)
{
	u32 opcode = UPIU_QUERY_OPCODE_READ_ATTR + (int) write;
	int ret;
	void *p;
	u32 offset = sizeof(struct ufs_sec_vlu_query_data);

	p = prepare_query_data(opcode, idn);
	if (IS_ERR(p))
		return PTR_ERR(p);

	if (write)
		*((u32 *) (p + offset)) = *valp;

	ret = send_query_cmd(bdev, p);
	if (ret < 0)
		goto out;

	if (!write)
		*valp = *((u32 *) (p + offset));
out:
	kfree(p);

	return ret;
}

int vlu_dev_get_region_boundary_locked(struct vlu_info *info, u32 *boundary)
{
	return query_attr(info->bdev,
			VLU_QUERY_ATTR_IDN_OPERATION_REGION_BOUNDARY, false,
			boundary);
}

int vlu_dev_set_region_boundary_locked(struct vlu_info *info, u32 boundary)
{
	return query_attr(info->bdev,
			VLU_QUERY_ATTR_IDN_OPERATION_REGION_BOUNDARY, true,
			&boundary);
}

#define REGION_IDN(region)	((region) ? \
				VLU_QUERY_ATTR_IDN_CURRENT_OP_REGION1_LENGTH : \
				VLU_QUERY_ATTR_IDN_CURRENT_OP_REGION0_LENGTH)

static int get_region_length_locked(struct block_device *bdev, u32 *length)
{
	int ret;
	int i;

	for (i = 0; i < VLU_MAX_REGION_CNT; i++) {
		// XXX: Must they be read from UFS?
		ret = query_attr(bdev, REGION_IDN(i), false, length + i);
		if (ret < 0)
			return ret;
	}

	return 0;
}

int vlu_dev_get_region_length_locked(struct vlu_info *info, u32 *length)
{
	return get_region_length_locked(info->bdev, length);
}

int vlu_dev_set_region_length_locked(struct vlu_info *info, int region,
		u32 length)
{
	return query_attr(info->bdev, REGION_IDN(region), true, &length);
}

int vlu_dev_get_memory_type(struct vlu_info *info)
{
	return query_descriptor(info->bdev, QUERY_DESC_IDN_UNIT,
			UNIT_DESC_PARAM_MEM_TYPE, 1);
}

int vlu_dev_set_enable_locked(struct vlu_info *info)
{
	return query_flag_vlu_en(info->bdev, UPIU_QUERY_OPCODE_SET_FLAG);
}

static int clear_enable(struct block_device *bdev)
{
	return query_flag_vlu_en(bdev, UPIU_QUERY_OPCODE_CLEAR_FLAG);
}

int vlu_dev_clear_enable_locked(struct vlu_info *info)
{
	return clear_enable(info->bdev);
}

#ifdef CONFIG_VLU_DEVICE_MOCK_TEST
static int query_vendor_support(struct block_device *bdev)
{
	return 1;
}

static int sanity_check(struct block_device *bdev, u32 *old_region_length_sum,
		u8 *host_protection)
{
	return 0;
}
#else
static int query_vendor_support(struct block_device *bdev)
{
	long long ret;

	ret = query_descriptor(bdev,
			VLU_QUERY_DESC_IDN_VENDOR_SPECIFIC_FEATURE_SUPPORT,
			VLU_DESC_PARAM_COMMON, 4);
	if (ret < 0)
		return (int) ret;
	return test_bit(6, (unsigned long *) &ret);
}

static int get_old_region_length_sum(struct block_device *bdev,
		u32 *old_region_length_sum)
{
	int ret;
	int i;
	u32 length[VLU_MAX_REGION_CNT];

	/*
	 * FIXME: We need a new command that quries the capacity used for all
	 * VLUs with the adjustment factor applied...
	 */
	ret = get_region_length_locked(bdev, length);
	if (ret < 0) {
		pr_err("%s: failed to get region length for %s: %d\n", __func__,
				bdev->bd_disk->disk_name, ret);
		return ret;
	}

	for (i = 0; i < VLU_MAX_REGION_CNT; i++)
		(*old_region_length_sum) += length[i];

	return 0;
}

static int sanity_check(struct block_device *bdev, u32 *old_region_length_sum,
		u8 *host_protection)
{
	int ret;
	int enable;

	enable = query_flag_vlu_en(bdev, UPIU_QUERY_OPCODE_READ_FLAG);
	if (enable == 0)
		return 0;

	if (enable < 0) {
		pr_err("%s: failed to query vlu enable %s: enable=%d\n",
				__func__, bdev->bd_disk->disk_name, enable);
		return enable;
	}

	pr_info("%s: try to disable vlu... bdev=%s enable=%d\n", __func__,
			bdev->bd_disk->disk_name, enable);
	enable = clear_enable(bdev);
	if (!enable)
		return 0;

	pr_err("%s: couldn't disable vlu... bdev=%s enable=%d\n", __func__,
			bdev->bd_disk->disk_name, enable);

	/*
	 * Here, decide to whether set host protection.
	 *
	 * At first, it tries to get the sum of the old region lengths and
	 * behaves as follows depending on an error and the old sum.
	 *
	 * On success:
	 * If the sum is non-zero, it sets host_protection to 1 and returns 0,
	 * which says init set host protection with the old sum.
	 * Otherwise, the sum is 0, it returns -EBUSY error that says not to
	 * use vlu completely.
	 *
	 * On error:
	 * The old sum is unknown. It sets host_protection to 1 and leaves
	 * old_region_length_sum as the initial value 0. Userspace vlu
	 * implementation can determine how to handle this. For example, it may
	 * set host protection with a certain region length or do nothing.
	 */
	ret = get_old_region_length_sum(bdev, old_region_length_sum);
	if (!ret && *old_region_length_sum == 0) {
		pr_info("%s: enabled, but zero reserve... don't allow init\n",
				__func__);
		return -EBUSY;
	}

	*host_protection = 1;
	pr_info("%s: host_protection with old_region_length_sum=%u\n",
			__func__, *old_region_length_sum);

	return 0;
}
#endif

int vlu_dev_check_device_locked(struct vlu_manager *vlum,
		struct block_device *bdev, u32 *old_region_length_sum,
		u8 *host_protection)
{
	vlum->device_support = query_vendor_support(bdev);
	if (vlum->device_support <= 0) {
		pr_err("%s: device does not support vlu: ret=%d\n", __func__,
				vlum->device_support);
		return -EOPNOTSUPP;
	}

	if (vlu_should_inject_fault(FAULT_SANITY_CHECK)) {
		return vlu_inject_fault(FAULT_SANITY_CHECK,
				old_region_length_sum, host_protection);
	}

	return sanity_check(bdev, old_region_length_sum, host_protection);
}
