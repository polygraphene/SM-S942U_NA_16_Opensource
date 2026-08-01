/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
 */
#ifndef __VLU_PRIVATE_H__
#define __VLU_PRIVATE_H__

#undef pr_fmt
#define pr_fmt(fmt) "vlu: " fmt

#include <linux/file.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/workqueue.h>
#include <linux/mutex.h>
#include <linux/blkdev.h>
#include <linux/device.h>
#include <asm-generic/bug.h>
#include <uapi/linux/vlu.h>

struct vlu_manager {
	int device_support;
	bool initialized;
	bool host_protection;
	unsigned long flags; /* flags not relevant with synchronization */
	struct miscdevice *misc;
	struct file *vlu_aware_fs;
	struct list_head vlus;
	struct workqueue_struct *wq;
	atomic64_t total_reserve_bytes;
};

enum {
	FLAGS_LT_LIMIT = 0,
	FLAGS_FS_CORRUPTED,
};

#define vlu_set_bit(nr, vlum) set_bit(nr, &(vlum)->flags)
#define vlu_clear_bit(nr, vlum) clear_bit(nr, &(vlum)->flags)
#define vlu_test_bit(nr, vlum) test_bit(nr, &(vlum)->flags)
#define vlu_test_and_set_bit(nr, vlum) test_and_set_bit(nr, &(vlum)->flags)
#define vlu_test_and_clear_bit(nr, vlum) test_and_clear_bit(nr, &(vlum)->flags)

struct vlu_memory_type {
	u8 memory_type;
	u8 adjust_factor;
	const char *description;
};

struct vlu_info {
#ifdef CONFIG_SYSFS
	dev_t dev;
#endif
	struct list_head entry;
	struct vlu_manager *vlum;	// module_exit()
	struct file *bdev_file;
	struct block_device *bdev;
	bool enabled;			// fVLUEn=0
	/*
	 * The lock is not required in most cases because vlu_info is
	 * maintained by per-file. However, we should take into account the
	 * case if the application clones file by dup().
	 */
	struct rw_semaphore rwsem;
	u64 region_boundary;
	u32 region_length[VLU_MAX_REGION_CNT]; // 4KB
	struct vlu_memory_type *memory_type;
};

struct vlu_work {
	struct work_struct work;
	void *private;
	int ret;
};

#define lock_vlu(inode)		inode_lock(inode)
#define unlock_vlu(inode)	inode_unlock(inode)

#define lock_vlu_info(info)		down_write(&(info)->rwsem)
#define unlock_vlu_info(info)		up_write(&(info)->rwsem)

#define lock_vlu_info_shared(info)	down_read(&(info)->rwsem)
#define unlock_vlu_info_shared(info)	up_read(&(info)->rwsem)

/* manager.c */
int vlu_queue_and_wait_work(void *private, work_func_t func);
int get_region_boundary_with_info(struct vlu_info *info,
		unsigned int *boundary);

/* device.c */
int vlu_dev_check_device_locked(struct vlu_manager *vlum,
		struct block_device *bdev, u32 *old_region_length_sum,
		u8 *host_protection);
#ifdef CONFIG_VLU_DEVICE_MOCK_TEST
int vlu_mock_bdev_add(void);
void vlu_mock_bdev_remove(void);
int vlu_mock_query(void *buffer);
#endif
int vlu_dev_destroy_locked(struct vlu_manager *vlum);
int vlu_dev_get_region_boundary_locked(struct vlu_info *info, u32 *boundary);
int vlu_dev_set_region_boundary_locked(struct vlu_info *info, u32 boundary);
int vlu_dev_set_enable_locked(struct vlu_info *info);
int vlu_dev_clear_enable_locked(struct vlu_info *info);
int vlu_dev_get_region_length_locked(struct vlu_info *info, u32 *length);
int vlu_dev_set_region_length_locked(struct vlu_info *info, int region,
		u32 length);
int vlu_dev_get_memory_type(struct vlu_info *info);

/* fs.c */
int vlu_fs_initialize_locked(struct vlu_manager *vlum, struct file *fs_root);
void vlu_fs_destroy_locked(struct vlu_manager *vlum);
void vlu_fs_clear_resource_fs(struct vlu_manager *vlum);
int vlu_fs_reserve_capacity_locked(struct file *fs_root, u64 capacity);
int vlu_fs_cancel_capacity_locked(struct file *fs_root, u64 capacity);

struct vlu_class {
	struct vlu_manager *vlum;
	struct class class;
};

/* sysfs.c */
#ifdef CONFIG_SYSFS
int vlu_init_info_sysfs(struct vlu_info *info);
void vlu_destroy_info_sysfs(struct vlu_info *info);
int vlu_init_sysfs(struct vlu_manager *vlum);
void vlu_destroy_sysfs(struct device *dev);
#else
static inline int vlu_init_info_sysfs(struct vlu_info *info) { return 0; }
static inline void vlu_destroy_info_sysfs(struct vlu_info *info) {}
static inline int vlu_init_sysfs(struct vlu_manager *vlum) { return 0; }
static inline void vlu_destroy_sysfs(struct device *dev) {}
#endif

enum {
	FAULT_SANITY_CHECK,
	FAULT_MAX,
};

/* fault_inject.c */
#ifdef CONFIG_VLU_FAULT_INJECTION
extern struct attribute_group vlu_fault_injection_group;
bool vlu_should_inject_fault(int fault);
int vlu_inject_fault(int fault, ...);
void vlu_disable_all_faults(void);
#else
static inline bool vlu_should_inject_fault(int fault) { return false; }
static inline int vlu_inject_fault(int fault, ...) { return 0; };
static inline void vlu_disable_all_faults(void) {}
#endif

/* error_record.c */
#ifdef CONFIG_VLU_ERROR_RECORD
int vlu_record_error(int err, int cmd);
extern struct class_attribute class_attr_error_records;
#endif

enum {
	VLU_CMD_CHECK,
	VLU_CMD_INIT,
	VLU_CMD_DESTROY,
	VLU_CMD_SET_DEVICE,
	VLU_CMD_GET_REGION_BOUNDARY,
	VLU_CMD_SET_REGION_BOUNDARY,
	VLU_CMD_ENABLE_DEVICE,
	VLU_CMD_DISABLE_DEVICE,
	VLU_CMD_GET_REGION_LENGTH,
	VLU_CMD_EXPAND_REGION_LENGTH,
	VLU_CMD_IS_EXPANDABLE,
	VLU_CMD_SET_HOST_PROTECTION,
	VLU_CMD_MAX,
};

#endif
