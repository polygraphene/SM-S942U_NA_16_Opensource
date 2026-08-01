#include <linux/device/class.h>
#include <linux/random.h>

#include "vlu_private.h"

static struct fault_info {
	void *data;
	int (*inject)(va_list *args);
	void (*free)(void);
} fault_info[] = {
	[FAULT_SANITY_CHECK] = { NULL, NULL, NULL },
};

static bool is_fault_inject_enabled(int id)
{
	return fault_info[id].inject != NULL;
}

bool vlu_should_inject_fault(int id)
{
	return is_fault_inject_enabled(id);
}

int vlu_inject_fault(int id, ...)
{
	va_list args;
	int ret;

	if (!is_fault_inject_enabled(id))
		return -EINVAL;

	va_start(args, id);
	ret = fault_info[id].inject(&args);
	va_end(args);

	return ret;
}

static void disable_fault_inject(int id)
{
	struct fault_info *fi = &fault_info[id];

	if (!is_fault_inject_enabled(id))
		return;

	fi->inject = NULL;

	if (fi->free)
		fi->free();
}

void vlu_disable_all_faults(void)
{
	int i;

	for (i = 0; i < FAULT_MAX; i++)
		disable_fault_inject(i);
}

static int sanity_check_inject(va_list *args)
{
	struct fault_info *fi = &fault_info[FAULT_SANITY_CHECK];
	u32 *old_region_length_sum = va_arg(*args, u32 *);
	u8 *host_protection = va_arg(*args, u8 *);

	switch ((long)fi->data) {
	case 0:
		// zero old reserve
		return -EBUSY;
	case -1:
		// failed to get old reserve
		*host_protection = 1;
		*old_region_length_sum = 0;
		break;
	default:
		// non-zero old reserve
		*host_protection = 1;
		*old_region_length_sum = (u32)(uintptr_t)fi->data;
	}

	return 0;
}

static ssize_t sanity_check_show(const struct class *class,
		const struct class_attribute *attr, char *buf)
{
	struct fault_info *fi = &fault_info[FAULT_SANITY_CHECK];

	return sysfs_emit(buf, "%d %ld\n",
			(int)is_fault_inject_enabled(FAULT_SANITY_CHECK),
			(long)fi->data);
}

static ssize_t sanity_check_store(const struct class *class,
		const struct class_attribute *attr, const char *buf,
		size_t count)
{
	struct fault_info *fi = &fault_info[FAULT_SANITY_CHECK];
	long old_region_length_sum;
	int ret;

	ret = kstrtol(buf, 10, &old_region_length_sum);
	if (ret) {
		disable_fault_inject(FAULT_SANITY_CHECK);
		return ret;
	}

	fi->inject = sanity_check_inject;
	fi->data = (void *)old_region_length_sum;

	return count;
}

static int bool_store_bit(const struct class *class, const char *buf, long bit)
{
	struct vlu_manager *vlum =
		container_of(class, struct vlu_class, class)->vlum;
	bool enable;
	int ret;

	ret = kstrtobool(buf, &enable);
	if (ret)
		return ret;

	if (enable)
		vlu_set_bit(bit, vlum);
	else
		vlu_clear_bit(bit, vlum);

	return 0;
}

/* Allow to store 0 unlike sysfs counterpart for falut injection purpose */
static ssize_t lt_limit_store(const struct class *class,
			      const struct class_attribute *attr,
			      const char *buf, size_t count)
{
	int ret;
	
	ret = bool_store_bit(class, buf, FLAGS_LT_LIMIT);
	if (ret)
		return ret;

	return count;
}

static ssize_t fs_corrupted_store(const struct class *class,
				  const struct class_attribute *attr,
				  const char *buf, size_t count)
{
	int ret;

	ret = bool_store_bit(class, buf, FLAGS_FS_CORRUPTED);
	if (ret)
		return ret;

	return count;
}

static CLASS_ATTR_RW(sanity_check);
static CLASS_ATTR_WO(lt_limit);
static CLASS_ATTR_WO(fs_corrupted);

static struct attribute *vlu_fault_injection_attrs[] = {
	&class_attr_fs_corrupted.attr,
	&class_attr_lt_limit.attr,
	&class_attr_sanity_check.attr,
	NULL,
};

struct attribute_group vlu_fault_injection_group = {
	.name = "fault_injection",
	.attrs = vlu_fault_injection_attrs,
};
