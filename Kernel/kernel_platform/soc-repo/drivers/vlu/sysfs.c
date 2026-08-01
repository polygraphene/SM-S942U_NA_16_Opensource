// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2024 Samsung Electronics Co., Ltd All Rights Reserved
 */
#include <linux/sysfs.h>
#include <linux/miscdevice.h>
#include "vlu_private.h"

static ssize_t enabled_show(struct device *dev, struct device_attribute *attr,
		char *buf)
{
	struct vlu_info *info = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n", info->enabled);
}

static ssize_t type_show(struct device *dev, struct device_attribute *attr,
		char *buf)
{
	struct vlu_info *info = dev_get_drvdata(dev);
	struct vlu_memory_type *type = info->memory_type;

	return sysfs_emit(buf, "0x%X %d %s\n", type->memory_type,
			type->adjust_factor, type->description);
}

static ssize_t region_boundary_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct vlu_info *info = dev_get_drvdata(dev);
	u32 val;

	if (info->region_boundary == ULLONG_MAX) {
		int ret;

		ret = get_region_boundary_with_info(info, &val);
		if (ret < 0)
			return ret;
	} else {
		val = (u32) info->region_boundary;
	}

	return sysfs_emit(buf, "%u\n", val);
}
static ssize_t region_length_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct vlu_info *info = dev_get_drvdata(dev);
	int len = 0;
	int i;

	for (i = 0; i < VLU_MAX_REGION_CNT; i++)
		len += sysfs_emit_at(buf, len, "%x ", info->region_length[i]);
	len += sysfs_emit_at(buf, len - 1, "\n");

	return --len;
}

DEVICE_ATTR_RO(enabled);
DEVICE_ATTR_RO(type);
DEVICE_ATTR_RO(region_boundary);
DEVICE_ATTR_RO(region_length);

static struct attribute *info_attrs[] = {
	&dev_attr_enabled.attr,
	&dev_attr_type.attr,
	&dev_attr_region_boundary.attr,
	&dev_attr_region_length.attr,
	NULL,
};
ATTRIBUTE_GROUPS(info);

static ssize_t device_support_show(const struct class *class,
		const struct class_attribute *attr, char *buf)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;

	return sysfs_emit(buf, "%ssupported\n",
			vlum->device_support <= 0 ? "not " : "");
}

static ssize_t initialized_show(const struct class *class,
		const struct class_attribute *attr, char *buf)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;

	return sysfs_emit(buf, "%d\n", vlum->initialized);
}

static ssize_t host_protection_show(const struct class *class,
		const struct class_attribute *attr, char *buf)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;

	return sysfs_emit(buf, "%d\n", vlum->host_protection);
}

static ssize_t total_reserve_bytes_show(const struct class *class,
		const struct class_attribute *attr, char *buf)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;

	return sysfs_emit(buf, "%lld\n",
			atomic64_read(&vlum->total_reserve_bytes));
}

static ssize_t lt_limit_show(const struct class *class,
		const struct class_attribute *attr, char *buf)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;

	return sysfs_emit(buf, "%d\n", (int)vlu_test_bit(FLAGS_LT_LIMIT, vlum));
}

static ssize_t lt_limit_store(const struct class *class,
		const struct class_attribute *attr, const char *buf,
		size_t count)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;
	bool enable;
	int ret;

	ret = kstrtobool(buf, &enable);
	if (ret)
		return ret;

	if (!enable)
		return -EINVAL;

	vlu_set_bit(FLAGS_LT_LIMIT, vlum);

	return count;
}

static ssize_t fs_corrupted_show(const struct class *class,
				 const struct class_attribute *attr, char *buf)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;

	return sysfs_emit(buf, "%d\n", (int)vlu_test_bit(FLAGS_FS_CORRUPTED, vlum));
}

static CLASS_ATTR_RO(device_support);
static CLASS_ATTR_RO(initialized);
static CLASS_ATTR_RO(host_protection);
static CLASS_ATTR_RO(total_reserve_bytes);
static CLASS_ATTR_RW(lt_limit);
static CLASS_ATTR_RO(fs_corrupted);

static struct attribute *vlu_global_attrs[] = {
	&class_attr_device_support.attr,
	&class_attr_initialized.attr,
	&class_attr_host_protection.attr,
	&class_attr_total_reserve_bytes.attr,
	&class_attr_lt_limit.attr,
	&class_attr_fs_corrupted.attr,
#ifdef CONFIG_VLU_ERROR_RECORD
	&class_attr_error_records.attr,
#endif
	NULL,
};
static struct attribute_group vlu_global_group = {
	.attrs = vlu_global_attrs,
};

static const struct attribute_group *vlu_class_groups[] = {
	&vlu_global_group,
#ifdef CONFIG_VLU_FAULT_INJECTION
	&vlu_fault_injection_group,
#endif
	NULL,
};

static struct vlu_class vlu_class = {
	.class = {
		.name = "vlu",
		.class_groups   = vlu_class_groups,
	},
};

int vlu_init_sysfs(struct vlu_manager *vlum)
{
	int ret;

	vlu_class.vlum = vlum;
	ret = class_register(&vlu_class.class);
	if (ret < 0) {
		vlu_class.vlum = NULL;
		pr_err("vlu: %s: %d", __func__, __LINE__);
	}

	return ret;
}

void vlu_destroy_sysfs(struct device *device)
{
	vlu_disable_all_faults();
	class_unregister(&vlu_class.class);
	vlu_class.vlum = NULL;
}

int vlu_init_info_sysfs(struct vlu_info *info)
{
	struct device *device;

	/*
	 * Set memory_type as minor since only one device per memory_type is
	 * supported.
	 * XXX: Need major?
	 */
	info->dev = MKDEV(0, info->memory_type->memory_type);

	device = device_create_with_groups(&vlu_class.class, NULL, info->dev,
			info, info_groups, info->memory_type->description);
	if (IS_ERR(device))
		return PTR_ERR(device);

	return 0;
}

void vlu_destroy_info_sysfs(struct vlu_info *info)
{
	device_destroy(&vlu_class.class, info->dev);
}
