/* SPDX-License-Identifier: GPL-2.0 WITH Linux-syscall-note */
#ifndef __UAPI_VLU_H__
#define __UAPI_VLU_H__
#include <linux/types.h>
#include <linux/ioctl.h>
#include <linux/limits.h>

#define VLU_RESERVE_UNIT		(4 << 20)
#define VLU_MAX_REGION_CNT		(2)

#define VLU_IOCTL_MAGIC			(0xf7)

/* Do not use nr 0 */
#define VLU_IOC_CHECK			_IOWR(VLU_IOCTL_MAGIC, 1, struct vlu_check_args)
#define VLU_IOC_INIT			_IOW(VLU_IOCTL_MAGIC, 2, __u32)
#define VLU_IOC_DESTROY			_IO(VLU_IOCTL_MAGIC, 3)
#define VLU_IOC_SET_DEVICE		_IOW(VLU_IOCTL_MAGIC, 4, struct vlu_set_device_args)
#define VLU_IOC_GET_REGION_BOUNDARY	_IOR(VLU_IOCTL_MAGIC, 5, __u32)
#define VLU_IOC_SET_REGION_BOUNDARY	_IOW(VLU_IOCTL_MAGIC, 6, __u32)
#define VLU_IOC_ENABLE_DEVICE		_IO(VLU_IOCTL_MAGIC, 7)
#define VLU_IOC_DISABLE_DEVICE		_IO(VLU_IOCTL_MAGIC, 8)
#define VLU_IOC_GET_REGION_LENGTH	_IOR(VLU_IOCTL_MAGIC, 9, struct vlu_get_region_length_args)
#define VLU_IOC_EXPAND_REGION_LENGTH	_IOW(VLU_IOCTL_MAGIC, 10, struct vlu_expand_region_length_args)
#define VLU_IOC_IS_EXPANDABLE		_IOR(VLU_IOCTL_MAGIC, 11, __u64)
#define VLU_IOC_SET_HOST_PROTECTION	_IOW(VLU_IOCTL_MAGIC, 12, struct vlu_host_protection_args)

struct vlu_check_args {
	__s32 fd;
	__u32 old_region_length_sum;
	__u8 host_protection;
};

struct vlu_host_protection_args {
	__s32 fd;
	__u32 old_region_length_sum;
};

struct vlu_set_device_args {
	__u8 path[PATH_MAX];
};

struct vlu_get_region_length_args {
	__u32 length[VLU_MAX_REGION_CNT];
};

struct vlu_expand_region_length_args {
	__u8	region;
	__u32	length;
};

#endif
