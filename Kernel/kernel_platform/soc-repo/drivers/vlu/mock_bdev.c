// SPDX-License-Identifier: GPL-2.0

#include <asm/page.h>
#include <linux/blk_types.h>
#include <linux/sysfb.h>
#include <linux/module.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>
#include <linux/idr.h>
#include <uapi/linux/vlu.h>
#include <ufs/ufs.h>
#include <ufs-sec-feature.h>
#include "vlu_private.h"

#ifndef VLU_BLOCK_SIZE
#define VLU_BLOCK_SIZE 4096
#endif

#ifndef SECTOR_SIZE
#define SECTOR_SIZE	(512)
#endif

#define B2S(blocks)	(((sector_t) (blocks)) * (VLU_BLOCK_SIZE / SECTOR_SIZE))
#define S2B(sectors)	((sectors) / (VLU_BLOCK_SIZE / SECTOR_SIZE))
#define R2S(regions)	\
	(((sector_t) (regions)) * (VLU_RESERVE_UNIT / SECTOR_SIZE))
#define S2R(sectors)	((sectors) / (VLU_RESERVE_UNIT / SECTOR_SIZE))

struct unit_desc_t {
	//00h
	__u8 reserve1[8];
	__u8 bMemoryType;
	__u8 reserve2[36];
};

struct vlu_mock_dev_t {
	bool enable;
	sector_t capacity;
	sector_t boundary;
	u8 *backing_dev;
	struct blk_mq_tag_set tag_set;
	struct gendisk *disk;
	struct unit_desc_t unit_desc;
	sector_t region0_len;
	sector_t region1_len;
	sector_t region_boundary;
};

static int major;
static DEFINE_IDA(vlu_mock_indexes);
static struct vlu_mock_dev_t *vlu_mock_dev;
static struct kobject *vlu_mock_kobj;
static struct kobject *mock_scsi_device_kobj;


static blk_status_t vlu_mock_queue_rq(struct blk_mq_hw_ctx *hctx,
		const struct blk_mq_queue_data *bd)
{
	struct request *rq = bd->rq;
	blk_status_t err = BLK_STS_OK;
	struct bio_vec bv;
	struct req_iterator iter;
	sector_t pos = blk_rq_pos(rq);
	struct vlu_mock_dev_t *vlu_mock = hctx->queue->queuedata;
	sector_t region_boundary = vlu_mock->region_boundary;
	sector_t region_length = pos < region_boundary ?
		vlu_mock->region0_len : region_boundary + vlu_mock->region1_len;

	if (!vlu_mock->enable && req_op(rq) != REQ_OP_READ) {
		pr_err("vlu_mock disabled\n");
		return BLK_STS_IOERR;
	}

	pr_info("vlu_mock: rq(%d) pos %llu len %u region0 %llu boundary %llu region1 %llu\n",
			req_op(rq), pos, blk_rq_sectors(rq),
			vlu_mock->region0_len, region_boundary,
			vlu_mock->region1_len);

	if (req_op(rq) != REQ_OP_READ &&
			pos + blk_rq_sectors(rq) > region_length) {
		pr_err("%s: %d exceed region%d length\n", __func__, req_op(rq),
				pos < region_boundary ? 0 : 1);

		return BLK_STS_TARGET;
	}

	blk_mq_start_request(rq);

	rq_for_each_segment(bv, rq, iter) {
		unsigned int len = bv.bv_len;
		void *buf;

		switch (req_op(rq)) {
		case REQ_OP_READ:
			buf = kmap_atomic(bv.bv_page) + bv.bv_offset;
			if (pos >= region_length || !vlu_mock->enable)
				memset(buf, 0, len);
			else
				memcpy(buf, vlu_mock->backing_dev +
						(pos << SECTOR_SHIFT), len);
			flush_dcache_page(bv.bv_page);
			kunmap_atomic(buf);
			break;
		case REQ_OP_WRITE:
			buf = kmap_atomic(bv.bv_page) + bv.bv_offset;
			flush_dcache_page(bv.bv_page);
			memcpy(vlu_mock->backing_dev + (pos << SECTOR_SHIFT),
					buf, len);
			kunmap_atomic(buf);
			break;
		default:
			err = BLK_STS_IOERR;
			goto end_request;
		}
		pos += (len >> SECTOR_SHIFT);
	}

end_request:
	blk_mq_end_request(rq, err);
	return BLK_STS_OK;
}

static const struct blk_mq_ops vlu_mock_mq_ops = {
	.queue_rq = vlu_mock_queue_rq,
};

static int vlu_mock_query_read_flag(u8 idn, bool *flag)
{
	switch (idn) {
	case QUERY_FLAG_IDN_SEC_VLU_EN:
		*flag = vlu_mock_dev->enable;
		break;
	default:
		pr_err("vlu_mock: illegal query ioctl data, idn 0x%x\n", idn);
		return -EINVAL;
	}

	return 0;
}

static int vlu_mock_query_set_flag(u8 idn, u32 opcode)
{
	switch (idn) {
	case QUERY_FLAG_IDN_SEC_VLU_EN:
		if (opcode == UPIU_QUERY_OPCODE_SET_FLAG) {
			if (vlu_mock_dev->enable)
				return -EINVAL;
			vlu_mock_dev->enable = true;
		} else {
			vlu_mock_dev->enable = false;
			vlu_mock_dev->region0_len = 0;
			vlu_mock_dev->region1_len = 0;
		}
		break;
	default:
		pr_err("vlu_mock: illegal query ioctl data, idn 0x%x\n", idn);
		return -EINVAL;
	}

	return 0;
}

static int vlu_mock_query_write_attr(u8 idn, u32 att)
{
	sector_t new_length;

	switch (idn) {
	case QUERY_ATTR_IDN_SEC_CUR_OP_REGION0_LEN:
		new_length = R2S(att);
		if (new_length <= vlu_mock_dev->region0_len) {
			pr_err("vlu_mock: Illegal new regin0_len %llu old %llu sectors\n",
					new_length, vlu_mock_dev->region0_len);
			return -EINVAL;
		}

		if (new_length > vlu_mock_dev->region_boundary) {
			pr_err("vlu_mock: Illegal new regin0_len %llu sectors boundary %llu sectors\n",
					new_length,
					vlu_mock_dev->region_boundary);
			return -EINVAL;
		}
		vlu_mock_dev->region0_len = new_length;
		break;
	case QUERY_ATTR_IDN_SEC_CUR_OP_REGION1_LEN:
		new_length = R2S(att);
		if (new_length <= vlu_mock_dev->region1_len) {
			pr_err("vlu_mock: Illegal new regin1_len %llu old %llu sectors\n",
					new_length, vlu_mock_dev->region1_len);
			return -EINVAL;
		}

		if (vlu_mock_dev->region_boundary + new_length - 1 >
				vlu_mock_dev->capacity) {
			pr_err("vlu_mock: Illegal new regin1_len %llu sectors, capacity %llu sectors\n",
					new_length, vlu_mock_dev->capacity);
			return -EINVAL;
		}

		vlu_mock_dev->region1_len = new_length;
		break;
	case QUERY_ATTR_IDN_SEC_OPER_REGION_BOUNDARY:
		new_length = B2S(att);
		if (att != UINT_MAX && new_length >= vlu_mock_dev->capacity) {
			pr_err("vlu_mock: Illegal new region boundary %llu, capacity %llu sectors\n",
					new_length, vlu_mock_dev->capacity);
			return -EINVAL;
		}
		vlu_mock_dev->region_boundary = new_length;
		break;
	default:
		pr_err("vlu_mock: illegal query ioctl data, idn 0x%x\n", idn);
		return -EINVAL;
	}

	return 0;
}

static int vlu_mock_query_read_attr(u8 idn, u32 *att)
{
	switch (idn) {
	case QUERY_ATTR_IDN_SEC_VLU_WRITE_COUNT:
		break;
	case QUERY_ATTR_IDN_SEC_CUR_OP_REGION0_LEN:
		*att = S2R(vlu_mock_dev->region0_len);
		break;
	case QUERY_ATTR_IDN_SEC_CUR_OP_REGION1_LEN:
		*att = S2R(vlu_mock_dev->region1_len);
		break;
	case QUERY_ATTR_IDN_SEC_OPER_REGION_BOUNDARY:
		*att = S2B(vlu_mock_dev->region_boundary);
		break;
	default:
		pr_err("vlu_mock: illegal query ioctl data, idn 0x%x\n", idn);
		return -EINVAL;
	}

	return 0;
}

static int vlu_mock_query_read_desc(struct ufs_sec_vlu_query_data *ioctl_data,
		u8 **desc, int *length)
{
	switch (ioctl_data->idn) {
	case QUERY_DESC_IDN_DEVICE:
	case QUERY_DESC_IDN_GEOMETRY:
		break;
	case QUERY_DESC_IDN_UNIT:
		*length = min_t(int, QUERY_DESC_MAX_SIZE, ioctl_data->buf_size);
		*desc = kzalloc(*length, GFP_KERNEL);
		if (!*desc) {
			pr_err("vlu_mock: Failed allocating %d bytes\n",
					*length);
			return -ENOMEM;
		}
		memcpy(*desc, &vlu_mock_dev->unit_desc, *length);
		break;
	default:
		pr_err("vlu_mock: illegal query ioctl data, idn 0x%x\n",
				ioctl_data->idn);
		return -EINVAL;
	}

	return 0;
}

int vlu_mock_query(void *buffer)
{
	struct ufs_sec_vlu_query_data *ioctl_data = buffer;
	int err = 0;
	void *data_ptr;
	u32 att = 0;
	u8 *desc = NULL;
	int length = 0;
	bool flag;
	size_t qd_len = sizeof(struct ufs_sec_vlu_query_data);

	switch (ioctl_data->opcode) {
	case UPIU_QUERY_OPCODE_READ_DESC:
		err = vlu_mock_query_read_desc(ioctl_data, &desc, &length);
		break;
	case UPIU_QUERY_OPCODE_READ_ATTR:
		err = vlu_mock_query_read_attr(ioctl_data->idn, &att);
		break;
	case UPIU_QUERY_OPCODE_WRITE_ATTR:
		att = *((u32 *) (buffer + qd_len));
		err = vlu_mock_query_write_attr(ioctl_data->idn, att);
		break;
	case UPIU_QUERY_OPCODE_READ_FLAG:
		err = vlu_mock_query_read_flag(ioctl_data->idn, &flag);
		break;
	case UPIU_QUERY_OPCODE_SET_FLAG:
	case UPIU_QUERY_OPCODE_CLEAR_FLAG:
		err = vlu_mock_query_set_flag(ioctl_data->idn,
				ioctl_data->opcode);
		break;
	default:
		pr_err("vlu_mock: default, goto einval opcode %x\n",
				ioctl_data->opcode);
		goto einval;
	}

	if (err) {
		pr_err("vlu_mock: Query for idn %x failed err %d, goto release_mem\n",
				ioctl_data->idn, err);
		goto release_mem;
	}

	switch (ioctl_data->opcode) {
	case UPIU_QUERY_OPCODE_READ_DESC:
		ioctl_data->buf_size = min_t(int, ioctl_data->buf_size, length);
		data_ptr = desc;
		break;
	case UPIU_QUERY_OPCODE_READ_ATTR:
		ioctl_data->buf_size = sizeof(u32);
		data_ptr = &att;
		break;
	case UPIU_QUERY_OPCODE_READ_FLAG:
		ioctl_data->buf_size = 1;
		data_ptr = &flag;
		break;
	case UPIU_QUERY_OPCODE_SET_FLAG:
	case UPIU_QUERY_OPCODE_CLEAR_FLAG:
	case UPIU_QUERY_OPCODE_WRITE_ATTR:
		goto release_mem;
	default:
		pr_err("vlu_mock: set attr buffer fail, ioctl_data.opcode %x goto einval\n",
				ioctl_data->opcode);
		goto einval;
	}

	memcpy(buffer + qd_len, data_ptr, ioctl_data->buf_size);
	goto release_mem;

einval:
	pr_err("vlu_mock: einval: illegal query ioctl data, opcode 0x%x, idn 0x%x err %d\n",
			ioctl_data->opcode, (unsigned int) ioctl_data->idn,
			err);
	err = -EINVAL;
release_mem:
	kfree(desc);
	return err;
}

static const struct block_device_operations vlu_mock_rq_ops = {
	.owner = THIS_MODULE,
};

static ssize_t enable_show(struct kobject *kobj, struct kobj_attribute *attr,
		char *buf)
{
	return sprintf(buf, "%s\n", vlu_mock_dev->enable?"enable":"disable");
}

static ssize_t enable_store(struct kobject *kobj, struct kobj_attribute *attr,
		const char *buf, size_t count)
{
	int ret;

	if (kstrtoint(buf, 10, &ret))
		pr_err("vlu_mock enable setting fail\n");

	if (ret)
		vlu_mock_dev->enable = true;
	else
		vlu_mock_dev->enable = false;

	return count;
}

static ssize_t region0_len_show(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%llu\n", vlu_mock_dev->region0_len);
}

static ssize_t region0_len_store(struct kobject *kobj,
		struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (kstrtoull(buf, 10, &vlu_mock_dev->region0_len))
		pr_err("vlu_mock enable setting fail\n");
	return count;
}

static ssize_t region1_len_show(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%llu\n", vlu_mock_dev->region1_len);
}

static ssize_t region1_len_store(struct kobject *kobj,
		struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (kstrtoull(buf, 10, &vlu_mock_dev->region1_len))
		pr_err("vlu_mock enable setting fail\n");
	return count;
}

static ssize_t region_boundary_show(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%llu\n", vlu_mock_dev->region_boundary);
}

static ssize_t region_boundary_store(struct kobject *kobj,
		struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (kstrtoull(buf, 10, &vlu_mock_dev->region_boundary))
		pr_err("vlu_mock enable setting fail\n");
	return count;
}

static struct kobj_attribute enable_attr = __ATTR(enable, 0664, enable_show,
		enable_store);
static struct kobj_attribute region0_len_attr = __ATTR(region0_len, 0664,
		region0_len_show, region0_len_store);
static struct kobj_attribute region1_len_attr = __ATTR(region1_len, 0664,
		region1_len_show, region1_len_store);
static struct kobj_attribute region_boundary_attr = __ATTR(region_boundary,
		0664, region_boundary_show, region_boundary_store);

static struct attribute *attrs[] = {
	&enable_attr.attr,
	&region0_len_attr.attr,
	&region1_len_attr.attr,
	&region_boundary_attr.attr,
	NULL,
};

static struct attribute_group attr_group = {
	.attrs = attrs,
};

static void init_unit_desc(void)
{
	vlu_mock_dev->unit_desc.bMemoryType = 0xff;
}

static ssize_t lun_memory_type_show(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "0xFF\n");
}

static struct kobj_attribute lun_memory_type_attr = __ATTR(lun_memory_type,
		0664, lun_memory_type_show, NULL);

static struct attribute *unit_descriptor_attrs[] = {
	&lun_memory_type_attr.attr,
	NULL,
};

static struct attribute_group unit_descriptor_attr_group = {
	.name	= "unit_descriptor",
	.attrs	= unit_descriptor_attrs,
};

static int add_mock_lun_memory_type_node(struct kobject *parent)
{
	int ret;

	mock_scsi_device_kobj = kobject_create_and_add("device", parent);
	if (!mock_scsi_device_kobj)
		return -ENOMEM;

	ret = sysfs_create_group(mock_scsi_device_kobj,
			&unit_descriptor_attr_group);
	if (ret) {
		kobject_put(mock_scsi_device_kobj);
		mock_scsi_device_kobj = NULL;
	}

	return ret;
};

int vlu_mock_bdev_add(void)
{
	int ret = 0;
	int minor;
	struct gendisk *disk;
	loff_t backing_dev_size_bytes = 1024*1024*1024;        //1024MB

	ret = register_blkdev(0, "vlu_mock");
	if (ret < 0)
		return ret;

	major = ret;
	vlu_mock_dev = kzalloc(sizeof(struct vlu_mock_dev_t), GFP_KERNEL);

	if (vlu_mock_dev == NULL) {
		ret = -ENOMEM;
		goto unregister_blkdev;
	}

	vlu_mock_dev->capacity = backing_dev_size_bytes >> SECTOR_SHIFT;
	vlu_mock_dev->backing_dev = kvmalloc(backing_dev_size_bytes,
			GFP_NOIO|__GFP_HIGHMEM);
	if (vlu_mock_dev->backing_dev == NULL) {
		ret = -ENOMEM;
		goto backing_dev_err;
	}

	memset(&vlu_mock_dev->tag_set, 0, sizeof(vlu_mock_dev->tag_set));
	vlu_mock_dev->tag_set.ops = &vlu_mock_mq_ops;
	vlu_mock_dev->tag_set.queue_depth = 128;
	vlu_mock_dev->tag_set.numa_node = NUMA_NO_NODE;
	vlu_mock_dev->tag_set.flags = BLK_MQ_F_SHOULD_MERGE |
		BLK_MQ_F_NO_SCHED_BY_DEFAULT | BLK_MQ_F_STACKING;
	vlu_mock_dev->tag_set.cmd_size = 0;
	vlu_mock_dev->tag_set.driver_data = vlu_mock_dev;
	vlu_mock_dev->tag_set.nr_hw_queues = 1;

	ret = blk_mq_alloc_tag_set(&vlu_mock_dev->tag_set);
	if (ret)
		goto backing_dev_err;

	disk = blk_mq_alloc_disk(&vlu_mock_dev->tag_set, NULL, vlu_mock_dev);
	if (IS_ERR(disk)) {
		ret = PTR_ERR(disk);
		goto tagset_err;
	}

	vlu_mock_dev->disk = disk;

	minor = ret = ida_alloc(&vlu_mock_indexes, GFP_KERNEL);
	if (ret < 0)
		goto cleanup_disk;

	disk->major = major;
	disk->first_minor = minor;
	disk->minors = 1;
	snprintf(disk->disk_name, DISK_NAME_LEN, "vlu_mock");
	disk->fops = &vlu_mock_rq_ops;
	disk->flags = GENHD_FL_NO_PART;
	set_capacity(disk, vlu_mock_dev->capacity);

	ret = add_disk(disk);
	if (ret < 0)
		goto cleanup_disk;

	vlu_mock_kobj = kobject_create_and_add("vlu_setting",
			&disk_to_dev(disk)->kobj);
	if (!vlu_mock_kobj) {
		ret = -ENOMEM;
		goto cleanup_disk;
	}

	ret = sysfs_create_group(vlu_mock_kobj, &attr_group);
	if (ret) {
		pr_err("vlu sysfs add fail");
		goto put_kobj;
	}

	ret = add_mock_lun_memory_type_node(&disk_to_dev(disk)->kobj);
	if (ret) {
		pr_err("%s: failed to add fake lun_memory_type: %d\n", __func__,
				ret);
		goto remove_sysfs_group;
	}

	init_unit_desc();

	return 0;

remove_sysfs_group:
	sysfs_remove_group(vlu_mock_kobj, &attr_group);
put_kobj:
	kobject_put(vlu_mock_kobj);
cleanup_disk:
	put_disk(vlu_mock_dev->disk);
tagset_err:
	kvfree(vlu_mock_dev->backing_dev);
backing_dev_err:
	kfree(vlu_mock_dev);
unregister_blkdev:
	unregister_blkdev(major, "vlu_mock");

	return ret;
}

void vlu_mock_bdev_remove(void)
{
	if (vlu_mock_dev->disk) {
		del_gendisk(vlu_mock_dev->disk);
		put_disk(vlu_mock_dev->disk);
	}

	if (mock_scsi_device_kobj) {
		sysfs_remove_group(mock_scsi_device_kobj,
				&unit_descriptor_attr_group);
		kobject_put(mock_scsi_device_kobj);
	}

	if (vlu_mock_kobj) {
		sysfs_remove_group(vlu_mock_kobj, &attr_group);
		kobject_put(vlu_mock_kobj);
	}

	unregister_blkdev(major, "vlu_mock");
	kvfree(vlu_mock_dev->backing_dev);
	kfree(vlu_mock_dev);
}
