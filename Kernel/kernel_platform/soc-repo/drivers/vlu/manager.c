// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
 */
#include <linux/minmax.h>
#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/align.h>
#include <linux/delay.h>
#include <linux/sizes.h>
#include <linux/statfs.h>
#include <linux/sec_debug.h>
#include "vlu.h"
#include "vlu_private.h"

#define R2B(region_length)	((u64)(region_length) * VLU_RESERVE_UNIT)
#define B2R(bytes)		((bytes) / VLU_RESERVE_UNIT)

static struct vlu_manager *vlum;

// FIXME: The adjusment factor is hard-coded now and needs to be revised once
// the QLC SPEC is fixed.
enum { CapAdjFacNone, CapAdjFacTLC, CapAdjFacMLC, CapAdjFacSLC };

static struct vlu_memory_type supported_memory_types[] = {
	{0xFF, CapAdjFacSLC,	"vlu_swap"},
	{0x00, CapAdjFacNone,	NULL},
};

static u64 __get_adjusted_length(u8 adjust_factor, u64 length)
{
	return length * (u64)adjust_factor;
}

static u64 get_adjusted_length(struct vlu_memory_type *memory_type, u64 length)
{
	return __get_adjusted_length(memory_type->adjust_factor, length);
}

static int vlu_control_open(struct inode *inode, struct file *file)
{
	file->private_data = NULL;
	return 0;
}

static int vlu_disable_device(struct file *control);

static int vlu_control_release(struct inode *inode, struct file *file)
{
	struct vlu_info *info = file->private_data;

	if (info) {
		pr_debug("%s: releasing %s\n", __func__,
				info->bdev->bd_disk->disk_name);

		if (!vlu_test_bit(FLAGS_FS_CORRUPTED, vlum) &&
		    unlikely(sec_debug_get_force_upload()))
			BUG_ON(info->enabled);

		if (unlikely(info->enabled)) {
			int ret = vlu_disable_device(file);
			pr_info("%s: force disable %s: %d\n", __func__,
					info->bdev->bd_disk->disk_name, ret);
		}

		vlu_destroy_info_sysfs(info);

		lock_vlu(inode);
		list_del(&info->entry);
		unlock_vlu(inode);

		fput(info->bdev_file);
		kfree(info);
		file->private_data = NULL;
	}

	return 0;
}

static int vlu_check_device(struct inode *inode, unsigned long arg)
{
	int ret;
	struct vlu_check_args kargs;
	struct file *bdev_fp;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (copy_from_user(&kargs, (struct vlu_check_args __user *)arg,
				sizeof(kargs)))
		return -EFAULT;

	bdev_fp = fget(kargs.fd);
	if (!bdev_fp) {
		pr_err("%s: bad fd %d\n", __func__, kargs.fd);
		return -EBADF;
	}

	if (!S_ISBLK(file_inode(bdev_fp)->i_mode)) {
		pr_err("%s: fd %d is not bdev\n", __func__, kargs.fd);
		ret = -EINVAL;
		goto out;
	}

	kargs.old_region_length_sum = 0;
	kargs.host_protection = 0;

	lock_vlu(inode);
	if (vlum->initialized || vlum->host_protection) {
		ret = -EALREADY;
		goto out_unlock;
	}

	ret = vlu_dev_check_device_locked(vlum, file_bdev(bdev_fp),
			&kargs.old_region_length_sum, &kargs.host_protection);
	if (ret < 0)
		pr_err("%s: failed to check %s: %d\n", __func__,
				file_bdev(bdev_fp)->bd_disk->disk_name, ret);
out_unlock:
	unlock_vlu(inode);
out:
	fput(bdev_fp);

	if (!ret && copy_to_user((struct vlu_check_args __user *)arg, &kargs,
				sizeof(kargs)))
		return -EFAULT;

	return ret;
}

static int __vlu_initialize(int fd)
{
	int ret;
	struct file *fs_root_fp;

	fs_root_fp = fget(fd);
	if (!fs_root_fp) {
		pr_err("%s: bad fd %d\n", __func__, fd);
		return -EBADF;
	}

	ret = vlu_fs_initialize_locked(vlum, fs_root_fp);
	if (ret < 0) {
		fput(fs_root_fp);
		pr_err("%s: failed to init fs: %d\n", __func__, ret);
	}

	return ret;
}

static int vlu_initialize(struct inode *inode, unsigned long arg)
{
	int ret;
	int fd;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (copy_from_user(&fd, (__u32 __user *)arg, sizeof(fd)))
		return -EFAULT;

	lock_vlu(inode);
	if (vlum->initialized || vlum->host_protection) {
		ret = -EALREADY;
		goto out;
	}

	ret = __vlu_initialize(fd);
	if (!ret)
		vlum->initialized = true;
out:
	unlock_vlu(inode);

	return ret;
}

static int vlu_set_host_protection(struct inode *inode, unsigned long arg)
{
	int ret = 0;
	struct vlu_host_protection_args kargs;
	u64 req;
	u64 cur;
	int again = 3;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	if (copy_from_user(&kargs, (struct vlu_host_protection_args __user *)arg,
				sizeof(kargs)))
		return -EFAULT;

	if (kargs.old_region_length_sum == 0)
		return -EINVAL;

	lock_vlu(inode);
	if (vlum->initialized || vlum->host_protection) {
		ret = -EALREADY;
		goto out;
	}

	vlum->host_protection = true;

	ret = __vlu_initialize(kargs.fd);
	if (ret < 0) {
		pr_err("%s: failed to init fs: %d\n", __func__, ret);
		goto out;
	}

	cur = req = __get_adjusted_length(3, /* FIXME: hard-code 3 */
				R2B(kargs.old_region_length_sum));
	while (cur) {
		ret = vlu_fs_reserve_capacity_locked(vlum->vlu_aware_fs, cur);
		if (ret == 0) {
			atomic64_add((s64)cur, &vlum->total_reserve_bytes);
			pr_info("%s: reserve done=%llu req=%llu\n",
					__func__, cur, req);
			break;
		}

		if (again) {
			again--;
			msleep(100);
		} else {
			/*
			 * TODO: Need to throttle repetition by elapsed time
			 * or the number of iterations, because this can take
			 * too much time in post-fs-data if
			 * old_region_length_sum is tens of GB. For 24GB, it
			 * will repeat 35 times in the worst case.
			 */
			cur /= 2;
		}

		pr_info("%s: retry cur=%llu again=%d ret=%d\n",
				__func__, cur, again, ret);
	}

	/*
	 * Just drop the file since no further communication is required.
	 * However, keep the file system reserving the capacity failed to get
	 * back from vlu.
	 *
	 * And, it's okay to destroy this module without clearing reserved
	 * capacity.
	 * The capacity becomes anonymous capacity that belongs to no one,
	 * because the file system will clear the in-memory vlu data structures
	 * while umounting even though there is no explicit disable request.
	 */
	vlu_fs_clear_resource_fs(vlum);

	if (unlikely(sec_debug_get_force_upload()))
		BUG();
out:
	unlock_vlu(inode);

	return ret;
}

static int vlu_destroy(struct inode *inode)
{
	int ret = 0;

	if (!capable(CAP_SYS_ADMIN))
		return -EPERM;

	lock_vlu(inode);
	if (!(vlum->initialized || vlum->host_protection)) {
		ret = -EOPNOTSUPP;
		goto out;
	}

	/*
	 * Can't be destroyed until all VLUs are released by close().
	 * XXX: Would it be better to wait here until the busy condition
	 * is resolved?
	 */
	if (!list_empty(&vlum->vlus)) {
		ret = -EBUSY;
		goto out;
	}

	vlu_fs_destroy_locked(vlum);

	vlum->initialized = false;
	vlum->host_protection = false;
	atomic64_set(&vlum->total_reserve_bytes, 0);
out:
	unlock_vlu(inode);

	return ret;
}

static int verify_and_set_memory_type(struct vlu_info *info)
{
	int memory_type = vlu_dev_get_memory_type(info);
	int i;

	if (memory_type < 0)
		return memory_type;

	for (i = 0; supported_memory_types[i].adjust_factor != CapAdjFacNone;
			i++) {
		if (supported_memory_types[i].memory_type == memory_type) {
			info->memory_type = &supported_memory_types[i];
			return 0;
		}
	}

	return -EINVAL;
}

#define NULL_TERMINATED(s, max)	(strnlen(s, max) < (max))

static int set_device_from_path(struct file *control, char *vlu_path)
{
	struct vlu_info *info;
	int ret;

	if (!NULL_TERMINATED(vlu_path, PATH_MAX))
		return -ENAMETOOLONG;

	lock_vlu(file_inode(control));
	if (!vlum->initialized || vlum->host_protection) {
		unlock_vlu(file_inode(control));
		return -EOPNOTSUPP;
	}
	unlock_vlu(file_inode(control));

	if (control->private_data)
		return -EBUSY;

	info = kzalloc(sizeof(struct vlu_info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;

	info->vlum = vlum;
	INIT_LIST_HEAD(&info->entry);
	init_rwsem(&info->rwsem);
	info->region_boundary = ULLONG_MAX;

	info->bdev_file = bdev_file_open_by_path(vlu_path, BLK_OPEN_READ, NULL,
			NULL);
	if (IS_ERR(info->bdev_file)) {
		ret = PTR_ERR(info->bdev_file);
		pr_err("%s: failed to get block_device from %s: %d\n",
				__func__, vlu_path, ret);
		goto err_free;
	}
	info->bdev = file_bdev(info->bdev_file);

	// advoid multiple execution of VLU_IOC_SET_DEVICE
	if (cmpxchg(&control->private_data, NULL, info) != NULL) {
		ret = -EBUSY;
		goto err_bdev_file_put;
	}

	ret = verify_and_set_memory_type(info);
	if (ret < 0) {
		pr_err("%s: failed to verify memory_type for %s: %d\n",
				__func__, vlu_path, ret);
		goto err_clear_private;
	}

	ret = vlu_init_info_sysfs(info);
	if (ret < 0) {
		pr_err("%s: failed to init sysfs for %s: %d\n",
				__func__, vlu_path, ret);
		goto err_clear_private;
	}

	// XXX: should we need an another lock instread of the inode lock?
	lock_vlu(file_inode(control));
	list_add_tail(&info->entry, &vlum->vlus);
	unlock_vlu(file_inode(control));

	pr_info("%s: set %s as %s done. memory_type=%x, adjust_factor=%u\n",
			__func__, vlu_path, info->memory_type->description,
			info->memory_type->memory_type,
			info->memory_type->adjust_factor);
	return 0;

err_clear_private:
	control->private_data = NULL;
err_bdev_file_put:
	fput(info->bdev_file);
err_free:
	kfree(info);
	return ret;
}

static int set_device_from_path_user(struct file *control, unsigned long arg)
{
	struct vlu_set_device_args *karg;
	int ret;

	karg = kmalloc(sizeof(*karg), GFP_KERNEL);
	if (!karg)
		return -ENOMEM;

	if (copy_from_user(karg, (struct vlu_set_device_args __user *) arg,
				sizeof(*karg))) {
		ret = -EFAULT;
		goto out;
	}

	ret = set_device_from_path(control, karg->path);
out:
	kfree(karg);
	return ret;
}

int get_region_boundary_with_info(struct vlu_info *info, unsigned int *boundary)
{
	int ret;

	lock_vlu_info_shared(info);
	ret = vlu_dev_get_region_boundary_locked(info, boundary);
	if (!ret)
		info->region_boundary = *boundary;
	unlock_vlu_info_shared(info);

	return ret;
}

static int get_region_boundary(struct file *control, unsigned int *boundary)
{
	struct vlu_info *info = control->private_data;

	if (!info)
		return -ENODEV;

	return get_region_boundary_with_info(info, boundary);
}

static int get_region_boundary_user(struct file *control, unsigned long arg)
{
	int ret;
	u32 val;

	ret = get_region_boundary(control, &val);
	if (ret < 0)
		return ret;

	if (copy_to_user((u32 __user *) arg, &val, sizeof(val)))
		return -EFAULT;

	return 0;
}

static int set_region_boundary(struct file *control, unsigned int boundary)
{
	struct vlu_info *info = control->private_data;
	int ret;

	if (!info)
		return -ENODEV;

	lock_vlu_info(info);
	if (info->enabled) {
		ret = -EPERM;
		goto out;
	}

	ret = vlu_dev_set_region_boundary_locked(info, boundary);
out:
	unlock_vlu_info(info);

	return ret;
}

static int set_region_boundary_user(struct file *control, unsigned long arg)
{
	u32 val;

	if (copy_from_user(&val, (u32 __user *) arg, sizeof(val)))
		return -EFAULT;

	return set_region_boundary(control, val);
}

static int vlu_enable_device(struct file *control)
{
	struct vlu_info *info = control->private_data;
	int ret;

	if (!info)
		return -ENODEV;

	lock_vlu_info(info);
	if (info->enabled) {
		ret = -EALREADY;
		goto out;
	}

	ret = vlu_dev_set_enable_locked(info);
	if (ret < 0) {
		pr_err("%s: failed to enable %s: %d\n", __func__,
				info->bdev->bd_disk->disk_name,
				ret);
		goto out;
	}

	info->enabled = true;
	pr_debug("%s: enable %s\n", __func__,
			info->bdev->bd_disk->disk_name);
out:
	unlock_vlu_info(info);
	return ret;
}

static int vlu_disable_device(struct file *control)
{
	struct vlu_info *info = control->private_data;
	int ret;
	int i;
	u64 total_region_length = 0;

	if (!info)
		return -ENODEV;

	lock_vlu_info(info);
	if (!info->enabled) {
		ret = -EALREADY;
		goto out;
	}

	ret = vlu_dev_clear_enable_locked(info);
	if (ret < 0) {
		pr_err("%s: failed to clear enabled %s: %d\n", __func__,
				info->bdev->bd_disk->disk_name,
				ret);
		goto out;
	}

	for (i = 0; i < VLU_MAX_REGION_CNT; i++)
		total_region_length += R2B(info->region_length[i]);

	ret = vlu_fs_cancel_capacity_locked(vlum->vlu_aware_fs,
			get_adjusted_length(info->memory_type,
				total_region_length));
	if (ret < 0) {
		pr_err("%s: failed to cancel capacity %llu %s: %d\n", __func__,
				total_region_length,
				info->bdev->bd_disk->disk_name,
				ret);
		goto out;
	}

	info->enabled = false;
	pr_debug("%s: disable %s\n", __func__,
			info->bdev->bd_disk->disk_name);
	atomic64_sub((s64)get_adjusted_length(info->memory_type,
				total_region_length),
			&vlum->total_reserve_bytes);
out:
	unlock_vlu_info(info);

	return ret;
}

static int get_region_length(struct file *control, unsigned int *length)
{
	struct vlu_info *info = control->private_data;
	int ret;

	if (!info)
		return -ENODEV;

	lock_vlu_info_shared(info);
	ret = vlu_dev_get_region_length_locked(info, length);
	if (ret < 0)
		pr_err("%s: failed to get region length for %s: %d\n", __func__,
				info->bdev->bd_disk->disk_name, ret);
	unlock_vlu_info_shared(info);

	return ret;
}

static int get_region_length_user(struct file *control, unsigned long arg)
{
	struct vlu_get_region_length_args karg;
	int ret;

	ret = get_region_length(control, karg.length);
	if (ret < 0)
		return ret;

	if (copy_to_user((struct vlu_get_region_length_args __user *) arg,
				&karg, sizeof(karg)))
		return -EFAULT;

	return 0;
}

#ifndef EFSCORRUPTED
#define EFSCORRUPTED EUCLEAN /* Filesystem is corrupted */
#endif

static int expand_region_length(struct file *control, unsigned int region,
		unsigned int length)
{
	struct vlu_info *info = control->private_data;
	loff_t new_total_region_length;
	loff_t adjusted_new_reserve_length;
	int ret;

	if (!info)
		return -ENODEV;

	if (length == 0 || region >= VLU_MAX_REGION_CNT)
		return -EINVAL;

	if (vlu_test_bit(FLAGS_LT_LIMIT, vlum))
		return -EPERM;

	if (vlu_test_bit(FLAGS_FS_CORRUPTED, vlum))
		return -EFSCORRUPTED;

	lock_vlu_info(info);
	if (!info->enabled) {
		ret = -EPERM;
		goto out_unlock;
	}

	new_total_region_length = (loff_t) info->region_length[0] +
		info->region_length[1] + length;
	if (R2B(new_total_region_length) > bdev_nr_bytes(info->bdev)) {
		ret = -ENOSPC;
		goto out_unlock;
	}

	adjusted_new_reserve_length = get_adjusted_length(info->memory_type,
			R2B(length));

	// reservation agreement with file system
	ret = vlu_fs_reserve_capacity_locked(vlum->vlu_aware_fs,
			adjusted_new_reserve_length);
	if (ret < 0) {
		pr_err("%s: fail to reserve capacity %u: %d\n",
				__func__, length, ret);
		goto out_unlock;
	}

	ret = vlu_dev_set_region_length_locked(info, region,
			info->region_length[region] + length);
	if (ret < 0) {
		int ret2 = vlu_fs_cancel_capacity_locked(vlum->vlu_aware_fs,
				adjusted_new_reserve_length);
		if (ret2 < 0) {
			pr_err("%s: fail to cancel capacity for error(%d) recovery for %s: %d\n",
					__func__, ret,
					info->memory_type->description, ret2);

			if (unlikely(sec_debug_get_force_upload()))
				BUG();

			goto out_add;
		}
		goto out_unlock;
	}

	info->region_length[region] += length;
out_add:
	atomic64_add((s64)get_adjusted_length(info->memory_type, R2B(length)),
				&vlum->total_reserve_bytes);
out_unlock:
	unlock_vlu_info(info);

	return ret;
}

static int expand_region_length_user(struct file *control, unsigned long arg)
{
	struct vlu_expand_region_length_args karg;

	if (copy_from_user(&karg,
			(struct vlu_expand_region_length_args __user *) arg,
			sizeof(karg)))
		return -EFAULT;

	return expand_region_length(control, karg.region, karg.length);
}

static int is_expandable(struct file *control, unsigned long long limit)
{
	struct dentry *dentry;
	struct kstatfs buf;
	int ret;

	lock_vlu(file_inode(control));
	if (!vlum->initialized) {
		unlock_vlu(file_inode(control));
		return -EOPNOTSUPP;
	}

	if (vlum->host_protection) {
		unlock_vlu(file_inode(control));
		return -EPERM;
	}

	dentry = dget(vlum->vlu_aware_fs->f_path.dentry);
	unlock_vlu(file_inode(control));

	if (vlu_test_bit(FLAGS_LT_LIMIT, vlum)) {
		ret = -EPERM;
		goto out;
	}

	if (vlu_test_bit(FLAGS_FS_CORRUPTED, vlum)) {
		ret = -EFSCORRUPTED;
		goto out;
	}

	if (!dentry->d_sb->s_op->statfs) {
		ret = -ENOSYS;
		goto out;
	}

	ret = dentry->d_sb->s_op->statfs(dentry, &buf);
	if (ret)
		goto out;

	if (buf.f_bavail * buf.f_bsize < umax(limit, SZ_1G))
		ret = -ENOSPC;
out:
	dput(dentry);
	return ret;
}

static int is_expandable_user(struct file *control, unsigned long arg)
{
	unsigned long long limit;

	if (get_user(limit, (unsigned long long __user *) arg))
		return -EFAULT;

	return is_expandable(control, limit);
}

#ifdef CONFIG_VLU_ERROR_RECORD
#define ERROR_HOOK_NAME(_name) _name##_error_hook

#define ERROR_HOOK(_name, _params, _args, _cmd)                \
	static int ERROR_HOOK_NAME(_name) _params              \
	{                                                      \
		int ret = vlu_record_error(_name _args, _cmd); \
		if (ret == -EFSCORRUPTED)                      \
			vlu_set_bit(FLAGS_FS_CORRUPTED, vlum); \
		return ret;                                    \
	}

#define ERROR_HOOK_USER(_name, _cmd)                                        \
	ERROR_HOOK(_name##_user, (struct file *control, unsigned long arg), \
		   (control, arg), _cmd)
#else
#define ERROR_HOOK_NAME(_name) _name
#define ERROR_HOOK(_name, _params, _args, _cmd) /* nothing */
#define ERROR_HOOK_USER(_name, _cmd) /* nothing */
#endif

ERROR_HOOK(vlu_check_device, (struct inode *inode, unsigned long arg),
	   (inode, arg), VLU_CMD_CHECK)

ERROR_HOOK(vlu_initialize, (struct inode *inode, unsigned long arg),
	   (inode, arg), VLU_CMD_INIT)

ERROR_HOOK(vlu_set_host_protection, (struct inode *inode, unsigned long arg),
	   (inode, arg), VLU_CMD_SET_HOST_PROTECTION)

ERROR_HOOK(vlu_destroy, (struct inode *inode), (inode), VLU_CMD_DESTROY)

ERROR_HOOK(set_device_from_path, (struct file *control, char *vlu_path),
	   (control, vlu_path), VLU_CMD_SET_DEVICE)
ERROR_HOOK_USER(set_device_from_path, VLU_CMD_SET_DEVICE)

ERROR_HOOK(get_region_boundary, (struct file *control, unsigned int *boundary),
	   (control, boundary), VLU_CMD_GET_REGION_BOUNDARY)
ERROR_HOOK_USER(get_region_boundary, VLU_CMD_GET_REGION_BOUNDARY)

ERROR_HOOK(set_region_boundary, (struct file *control, unsigned int boundary),
	   (control, boundary), VLU_CMD_SET_REGION_BOUNDARY)
ERROR_HOOK_USER(set_region_boundary, VLU_CMD_SET_REGION_BOUNDARY)

ERROR_HOOK(vlu_enable_device, (struct file *control), (control),
	   VLU_CMD_ENABLE_DEVICE)

ERROR_HOOK(vlu_disable_device, (struct file *control), (control),
	   VLU_CMD_DISABLE_DEVICE)

ERROR_HOOK(get_region_length, (struct file *control, unsigned int *length),
	   (control, length), VLU_CMD_GET_REGION_LENGTH)
ERROR_HOOK_USER(get_region_length, VLU_CMD_GET_REGION_LENGTH)

ERROR_HOOK(expand_region_length,
	   (struct file *control, unsigned int region, unsigned int length),
	   (control, region, length), VLU_CMD_EXPAND_REGION_LENGTH)
ERROR_HOOK_USER(expand_region_length, VLU_CMD_EXPAND_REGION_LENGTH)

ERROR_HOOK(is_expandable, (struct file *control, unsigned long long limit),
	   (control, limit), VLU_CMD_IS_EXPANDABLE)
ERROR_HOOK_USER(is_expandable, VLU_CMD_IS_EXPANDABLE)

const struct vlu_operations vlu_ops = {
	.set_device		= ERROR_HOOK_NAME(set_device_from_path),
	.get_region_boundary	= ERROR_HOOK_NAME(get_region_boundary),
	.set_region_boundary	= ERROR_HOOK_NAME(set_region_boundary),
	.enable_device		= ERROR_HOOK_NAME(vlu_enable_device),
	.disable_device		= ERROR_HOOK_NAME(vlu_disable_device),
	.get_region_length	= ERROR_HOOK_NAME(get_region_length),
	.expand_region_length	= ERROR_HOOK_NAME(expand_region_length),
	.is_expandable		= ERROR_HOOK_NAME(is_expandable),
};
EXPORT_SYMBOL(vlu_ops);

static long vlu_control_ioctl(struct file *control, unsigned int cmd,
		unsigned long arg)
{
	struct inode *inode = file_inode(control);

	switch (cmd) {
	case VLU_IOC_CHECK:
		return ERROR_HOOK_NAME(vlu_check_device)(inode, arg);
	case VLU_IOC_SET_HOST_PROTECTION:
		return ERROR_HOOK_NAME(vlu_set_host_protection)(inode, arg);
	case VLU_IOC_INIT:
		return ERROR_HOOK_NAME(vlu_initialize)(inode, arg);
	case VLU_IOC_DESTROY:
		return ERROR_HOOK_NAME(vlu_destroy)(inode);
	case VLU_IOC_SET_DEVICE:
		return ERROR_HOOK_NAME(set_device_from_path_user)(control, arg);
	case VLU_IOC_GET_REGION_BOUNDARY:
		return ERROR_HOOK_NAME(get_region_boundary_user)(control, arg);
	case VLU_IOC_SET_REGION_BOUNDARY:
		return ERROR_HOOK_NAME(set_region_boundary_user)(control, arg);
	case VLU_IOC_ENABLE_DEVICE:
		return ERROR_HOOK_NAME(vlu_enable_device)(control);
	case VLU_IOC_DISABLE_DEVICE:
		return ERROR_HOOK_NAME(vlu_disable_device)(control);
	case VLU_IOC_GET_REGION_LENGTH:
		return ERROR_HOOK_NAME(get_region_length_user)(control, arg);
	case VLU_IOC_EXPAND_REGION_LENGTH:
		return ERROR_HOOK_NAME(expand_region_length_user)(control, arg);
	case VLU_IOC_IS_EXPANDABLE:
		return ERROR_HOOK_NAME(is_expandable_user)(control, arg);
	default:
		return -ENOTTY;
	}
	return 0;
}

int vlu_queue_and_wait_work(void *private, work_func_t func)
{
	struct vlu_work vw = {
		.private = private,
		.ret = 0,
	};

	INIT_WORK_ONSTACK(&vw.work, func);
	queue_work(vlum->wq, &vw.work);

	flush_work(&vw.work);
	destroy_work_on_stack(&vw.work);

	return vw.ret;
}

const struct file_operations vlu_control_operations = {
	.owner		= THIS_MODULE,
	.open		= vlu_control_open,
	.release	= vlu_control_release,
	.unlocked_ioctl	= vlu_control_ioctl,
};

static struct miscdevice vlu_miscdevice = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "vlu",
	.fops	= &vlu_control_operations,
};

static int __init vlu_init(void)
{
	int ret;

	vlum = kzalloc(sizeof(struct vlu_manager), GFP_KERNEL);
	if (!vlum)
		return -ENOMEM;

	vlum->wq = alloc_workqueue("vlum",
			WQ_MEM_RECLAIM | WQ_HIGHPRI | WQ_FREEZABLE, 0);
	if (!vlum->wq) {
		ret = -ENOMEM;
		goto out_free;
	}

	INIT_LIST_HEAD(&vlum->vlus);
	ret = misc_register(&vlu_miscdevice);
	if (ret < 0) {
		pr_err("unable to register misc device: %d\n", ret);
		goto out_destroy_workqueue;
	}

	ret = vlu_init_sysfs(vlum);
	if (ret < 0)
		goto out_deregister;
	vlum->misc = &vlu_miscdevice;

#ifdef CONFIG_VLU_DEVICE_MOCK_TEST
	ret = vlu_mock_bdev_add();
	if (ret < 0) {
		pr_err("unable to add vlu_mock_bdev: %d\n", ret);
		goto out_destroy_sysfs;
	}
#endif

	return 0;

#ifdef CONFIG_VLU_DEVICE_MOCK_TEST
out_destroy_sysfs:
	vlu_destroy_sysfs(vlu_miscdevice.this_device);
	vlum->misc = NULL;
#endif
out_deregister:
	misc_deregister(&vlu_miscdevice);
out_destroy_workqueue:
	destroy_workqueue(vlum->wq);
out_free:
	kfree(vlum);
	vlum = NULL;
	return ret;
}

static void __exit vlu_exit(void)
{
#ifdef CONFIG_VLU_DEVICE_MOCK_TEST
	vlu_mock_bdev_remove();
#endif
	vlu_destroy_sysfs(vlu_miscdevice.this_device);
	if (WARN_ON(vlum->vlu_aware_fs))
		vlu_fs_clear_resource_fs(vlum);
	misc_deregister(&vlu_miscdevice);
	destroy_workqueue(vlum->wq);
	kfree(vlum);
	vlum = NULL;
}

subsys_initcall(vlu_init);
module_exit(vlu_exit);

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Samsung Corporation");
MODULE_DESCRIPTION("Virtual Logical Unit");
