// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/slab.h>

struct sec_class_mdldata {
	struct class *class;
	atomic_t count;
};

/* CAUTION : Do not be declared as external sec_class  */
static struct sec_class_mdldata *sec_class;

static struct class *__get_class(struct sec_class_mdldata *mdldata)
{
	if (unlikely(!mdldata)) {
		pr_err("Not yet created class(sec)!\n");
		/* NOTE: BUG_ON can be called only for built-in. */
		BUG_ON(IS_BUILTIN(CONFIG_SEC_CLASS));
	}

	if (IS_ERR(mdldata->class)) {
		pr_err("Failed to create class(sec) %ld\n",
		       PTR_ERR(mdldata->class));
		/* NOTE: BUG_ON can be called only for built-in. */
		BUG_ON(IS_BUILTIN(CONFIG_SEC_CLASS));
	}

	return mdldata->class;
}

static int sec_class_match_device_by_name(struct device *dev, const void *data)
{
	const char *name = data;

	return sysfs_streq(name, dev_name(dev));
}

static inline struct device *
__cls_dev_get_by_name(struct sec_class_mdldata *mdldata, const char *name)
{
	struct class *class = __get_class(mdldata);

	return class_find_device(class, NULL, name,
				 sec_class_match_device_by_name);
}

struct device *sec_dev_get_by_name(const char *name)
{
	struct sec_class_mdldata *mdldata = sec_class;

	return __cls_dev_get_by_name(mdldata, name);
}
EXPORT_SYMBOL_GPL(sec_dev_get_by_name);

static inline struct device *
__cls_device_create(struct sec_class_mdldata *mdldata, void *drvdata,
		    const char *fmt)
{
	struct class *class = __get_class(mdldata);
	struct device *dev;

	dev = device_create(class, NULL, atomic_inc_return(&mdldata->count),
			    drvdata, "%s", fmt);
	if (IS_ERR(dev))
		pr_err("Failed to create device %s %ld\n", fmt, PTR_ERR(dev));
	else
		pr_debug("%s : %d\n", fmt, dev->devt);

	return dev;
}

struct device *sec_device_create(void *drvdata, const char *fmt)
{
	struct sec_class_mdldata *mdldata = sec_class;

	return __cls_device_create(mdldata, drvdata, fmt);
}
EXPORT_SYMBOL_GPL(sec_device_create);

static inline void __cls_device_destroy(struct sec_class_mdldata *mdldata,
					dev_t devt)
{
	if (unlikely(!devt)) {
		pr_err("Not allowed to destroy dev\n");
	} else {
		struct class *class = __get_class(mdldata);

		pr_info("%d\n", devt);
		device_destroy(class, devt);
	}
}

void sec_device_destroy(dev_t devt)
{
	struct sec_class_mdldata *mdldata = sec_class;

	return __cls_device_destroy(mdldata, devt);
}
EXPORT_SYMBOL_GPL(sec_device_destroy);

static int __init sec_class_init(void)
{
	struct sec_class_mdldata *mdldata;
	struct class *class;

	mdldata = kzalloc(sizeof(*mdldata), GFP_KERNEL);
	if (!mdldata)
		return -ENOMEM;

	class = class_create("sec");
	if (IS_ERR(class)) {
		pr_err("Failed to create class(sec) %ld\n", PTR_ERR(class));
		return PTR_ERR(class);
	}

	mdldata->class = class;
	sec_class = mdldata;

	return 0;
}
core_initcall(sec_class_init);

MODULE_AUTHOR("Samsung Electronics");
MODULE_DESCRIPTION("sec-class");
MODULE_LICENSE("GPL v2");
