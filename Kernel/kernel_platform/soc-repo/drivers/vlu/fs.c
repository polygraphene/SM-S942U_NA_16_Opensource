// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
 */
#include "vlu_private.h"

#ifdef CONFIG_VLU_FS_MOCK_TEST
#include <linux/fileattr.h>
#include <uapi/linux/f2fs.h>
#endif

#define FS_IOC_VLU_ENABLE		_IOW('X', 128, unsigned long)
#define FS_IOC_VLU_DISABLE		_IOW('X', 129, unsigned long)
#define FS_IOC_VLU_RESERVE_CAPACITY	_IOW('X', 130, unsigned long)
#define FS_IOC_VLU_CANCEL_CAPACITY	_IOW('X', 131, unsigned long)

struct vlu_fs_work_data {
	struct file *fs_root;
	unsigned int cmd;
	unsigned long arg;
};

#ifndef CONFIG_VLU_FS_MOCK_TEST
/* copied from fs/ioctl.c */
static long do_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	int error = -ENOTTY;

	if (!filp->f_op->unlocked_ioctl)
		goto out;

	error = filp->f_op->unlocked_ioctl(filp, cmd, arg);
	if (error == -ENOIOCTLCMD)
		error = -ENOTTY;
out:
	return error;
}

static void ioctl_workfn(struct work_struct *work)
{
	struct vlu_work *vw = container_of(work, struct vlu_work, work);
	struct vlu_fs_work_data *data = vw->private;

	vw->ret = do_ioctl(data->fs_root, data->cmd,
			(unsigned long) &data->arg);
}
#else
static int prepare_mock_file(struct file *file)
{
	struct fileattr fa = { .flags_valid = true };
	int ret;

	ret = vfs_fileattr_get(file->f_path.dentry, &fa);
	if (ret < 0)
		return ret;

	if (fa.flags & FS_COMPR_FL)
		return -EINVAL;

	ret = vfs_truncate(&file->f_path, 0);
	if (ret < 0)
		return ret;

	/*
	 * FIXME: sanity checking on pinning
	 * It's currently unavailable because F2FS_IOC_SET_PIN_FILE gets
	 * user buffer. So, the test program is responsible for pinning the
	 * file.
	 * ret = vfs_ioctl(file, F2FS_IOC_SET_PIN_FILE, (unsigned long) &pin);
	 */
	return ret;
}

static void ioctl_workfn(struct work_struct *work)
{
	struct vlu_work *vw = container_of(work, struct vlu_work, work);
	struct vlu_fs_work_data *data = vw->private;

	switch (data->cmd) {
	case FS_IOC_VLU_ENABLE:
		vw->ret = prepare_mock_file(data->fs_root);
		break;
	case FS_IOC_VLU_DISABLE:
		vw->ret = vfs_truncate(&data->fs_root->f_path, 0);
		break;
	case FS_IOC_VLU_RESERVE_CAPACITY:
		if (data->arg)
			vw->ret = vfs_fallocate(data->fs_root, 0,
					file_inode(data->fs_root)->i_size,
					data->arg);
		else
			/*
			 * for UFS fault injection and real FS implementation
			 * compatibility
			 */
			vw->ret = 0;
		break;
	case FS_IOC_VLU_CANCEL_CAPACITY:
		vw->ret = vfs_truncate(&data->fs_root->f_path,
			file_inode(data->fs_root)->i_size - data->arg);
		break;
	}
}
#endif

static int send_fs_command(struct file *fs_root, unsigned int cmd,
		unsigned long arg)
{
	int ret;
	struct vlu_fs_work_data data = {
		// VLU may be destroyed during the workqueue execution.
		.fs_root = get_file(fs_root),
		.cmd = cmd,
		.arg = arg,
	};

	ret = vlu_queue_and_wait_work(&data, ioctl_workfn);
	fput(fs_root);

	return ret;
}

int vlu_fs_reserve_capacity_locked(struct file *fs_root, u64 capacity)
{
	return send_fs_command(fs_root, FS_IOC_VLU_RESERVE_CAPACITY, capacity);
}

int vlu_fs_cancel_capacity_locked(struct file *fs_root, u64 capacity)
{
	return send_fs_command(fs_root, FS_IOC_VLU_CANCEL_CAPACITY, capacity);
}

static int enable_resource_fs(struct file *fs_root)
{
	return send_fs_command(fs_root, FS_IOC_VLU_ENABLE, 0);
}

static int disable_resource_fs(struct file *fs_root)
{
	return send_fs_command(fs_root, FS_IOC_VLU_DISABLE, 0);
}

int vlu_fs_initialize_locked(struct vlu_manager *vlum, struct file *fs_root)
{
	int ret;

	if (WARN_ON(vlum->vlu_aware_fs))
		return -EBUSY;

	ret = enable_resource_fs(fs_root);
	if (ret < 0) {
		pr_err("%s: failed to enable resource fs: %d\n", __func__,
				ret);
		return ret;
	}

	vlum->vlu_aware_fs = fs_root;

	return ret;
}

void vlu_fs_clear_resource_fs(struct vlu_manager *vlum)
{
	fput(vlum->vlu_aware_fs);
	vlum->vlu_aware_fs = NULL;
}

void vlu_fs_destroy_locked(struct vlu_manager *vlum)
{
	if (vlum->vlu_aware_fs == NULL)
		return;

	disable_resource_fs(vlum->vlu_aware_fs);
	vlu_fs_clear_resource_fs(vlum);
}
