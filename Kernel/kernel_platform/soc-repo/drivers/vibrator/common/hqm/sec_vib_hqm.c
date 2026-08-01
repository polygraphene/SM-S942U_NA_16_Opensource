// SPDX-License-Identifier: GPL-2.0
/*
 * TODO: Add test description.
 */

#include <linux/device.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>

#include <linux/vibrator/sec_vib_hqm.h>

static int is_skip_list(int index)
{
	int ret = 0;

	switch (index) {
	default:
		break;
	}

	return ret;
}

const char vib_param_print[VIB_HW_PARAM_MAX][MAX_HW_PARAM_STRING] = {
	{"V_PROBE"},
	{"V_FWERR"},
	{"V_I2C"},
};

static unsigned long long strtoull(char *ptr, char **end, int base)
{
	unsigned long long ret = 0;

	if (base > 36)
		goto out;

	while (*ptr) {
		int digit;

		if (*ptr >= '0' && *ptr <= '9' && *ptr < '0' + base)
			digit = *ptr - '0';
		else if (*ptr >= 'A' && *ptr < 'A' + base - 10)
			digit = *ptr - 'A' + 10;
		else if (*ptr >= 'a' && *ptr < 'a' + base - 10)
			digit = *ptr - 'a' + 10;
		else
			break;

		ret *= base;
		ret += digit;
		ptr++;
	}

out:
	if (end)
		*end = (char *)ptr;

	return ret;
}

unsigned long long *get_vib_hw_param(struct sec_vib_hqm_drvdata *ddata, enum vib_hw_param index)
{
	if (index < 0 || index >= VIB_HW_PARAM_MAX) {
		pr_err("%s vib_hw_param is out of bound\n", __func__);
		return NULL;
	}

	if (!ddata) {
		pr_err("%s ddata structure is null\n", __func__);
		return NULL;
	}

	return &(ddata->hw_param[index]);
}
EXPORT_SYMBOL(get_vib_hw_param);

int inc_vib_hw_param(struct sec_vib_hqm_drvdata *ddata, enum vib_hw_param index)
{
	int ret = 0;

	if (index < 0 || index >= VIB_HW_PARAM_MAX) {
		pr_err("%s vib_hw_param is out of bound\n", __func__);
		ret = -ENOMEM;
		return ret;
	}

	if (!ddata) {
		pr_err("%s ddata structure is null\n", __func__);
		ret = -ENOENT;
		return ret;
	}

	ddata->hw_param[index]++;
	return ret;
}
EXPORT_SYMBOL(inc_vib_hw_param);

static ssize_t vib_hw_param_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct sec_vib_hqm_drvdata *ddata = dev_get_drvdata(dev);
	int index = 0, ret = 0;
	unsigned long long *p_param = NULL;

	pr_info("%s start ++\n", __func__);
	for (index = 0; index < VIB_HW_PARAM_MAX; index++) {
		p_param = get_vib_hw_param(ddata, index);
		if (p_param)
			ret += sprintf(buf + ret, "%llu ", *p_param);
		else
			ret += sprintf(buf + ret, "0 ");
	}
	ret += sprintf(buf + ret, "\n");
	return ret;
}

static ssize_t vib_hw_param_store(struct device *dev,
		struct device_attribute *devattr, const char *buf, size_t size)
{
	struct sec_vib_hqm_drvdata *ddata = dev_get_drvdata(dev);
	unsigned long long prev_hw_param[VIB_HW_PARAM_MAX] = {0, };
	unsigned long long *p_param = NULL;
	int index = 0;
	size_t ret = -ENOMEM;
	char *token, *str = (char *)buf;

	pr_info("%s start ++\n", __func__);
	if (size > MAX_HW_PARAM_STR_LEN) {
		pr_err("%s size(%zu) is too long.\n", __func__, size);
		goto error;
	}

	ret = size;
	if (size < VIB_HW_PARAM_MAX) {
		pr_err("%s efs file is not created correctly.\n", __func__);
		goto error;
	}
	for (index = 0; index < VIB_HW_PARAM_MAX; index++) {
		token = strsep(&str, " ");
		if (token)
			prev_hw_param[index] = strtoull(token, NULL, 10);

		if (!token || (prev_hw_param[index] > HWPARAM_DATA_LIMIT))
			goto error;
	}

	for (index = 0; index < VIB_HW_PARAM_MAX; index++) {
		p_param = get_vib_hw_param(ddata, index);
		if (p_param)
			*p_param += prev_hw_param[index];
	}
error:
	return ret;
}
static DEVICE_ATTR_RW(vib_hw_param);

static ssize_t hw_param_show(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct sec_vib_hqm_drvdata *ddata = dev_get_drvdata(dev);
	int index = 0, ret = 0;
	unsigned long long *p_param = NULL;

	pr_info("%s start ++\n", __func__);
	for (index = 0; index < VIB_HW_PARAM_MAX; index++) {
		if (!is_skip_list(index)) {
			p_param = get_vib_hw_param(ddata, index);
			if (p_param)
				ret += sprintf(buf + ret, "\"%s\":\"%llu\",",
					vib_param_print[index], *p_param);
			else
				ret += sprintf(buf + ret, "\"%s\":\"0\",",
					vib_param_print[index]);
		}
	}
	ret += sprintf(buf + ret - 1, "\n");
	return ret;
}

static ssize_t hw_param_store(struct device *dev,
		struct device_attribute *devattr, const char *buf, size_t size)
{
	struct sec_vib_hqm_drvdata *ddata = dev_get_drvdata(dev);
	int index = 0;
	size_t ret = -ENOMEM;
	char *str = (char *)buf;
	unsigned long long *p_param = NULL;

	if (size > 2) {
		pr_err("%s size(%zu) is too long.\n", __func__, size);
		goto error;
	}
	ret = size;
	pr_info("%s : %s\n", __func__, str);
	if (!strncmp(str, "c", 1))
		for (index = 0; index < VIB_HW_PARAM_MAX; index++) {
			p_param = get_vib_hw_param(ddata, index);
			if (p_param)
				*p_param = 0;
		}
error:
	return ret;
}
static DEVICE_ATTR_RW(hw_param);

static struct attribute *vib_hqm_sys_attr[] = {
	&dev_attr_vib_hw_param.attr,
	&dev_attr_hw_param.attr,
	NULL,
};

static struct attribute_group vib_hqm_sys_attr_group = {
	.attrs = vib_hqm_sys_attr,
};

int sec_vib_hqm_register(struct sec_vib_hqm_drvdata *ddata)
{
	int ret = 0;

	if (!ddata) {
		ret = -ENODEV;
		pr_err("%s no ddata\n", __func__);
		goto err_nodev;
	}

	/* create /sys/class/sec_vib */
	ddata->to_class = class_create("sec_vib");
	if (IS_ERR(ddata->to_class)) {
		ret = PTR_ERR(ddata->to_class);
		goto err_class_create;
	}

	ddata->to_dev = device_create(ddata->to_class, NULL, MKDEV(0, 0), ddata, "hqm");
	if (IS_ERR(ddata->to_dev)) {
		ret = PTR_ERR(ddata->to_dev);
		goto err_device_create;
	}

	dev_set_drvdata(ddata->to_dev, ddata);

	ret = sysfs_create_group(&ddata->to_dev->kobj, &vib_hqm_sys_attr_group);
	if (ret) {
		ret = -ENODEV;
		pr_err("Failed to create sysfs %d\n", ret);
		goto err_sysfs;
	}

	pr_info("%s done\n", __func__);
	ddata->is_registered = true;
	return ret;
err_sysfs:
	dev_set_drvdata(ddata->to_dev, NULL);
	device_destroy(ddata->to_class, MKDEV(0, 0));
err_device_create:
	class_destroy(ddata->to_class);
err_class_create:
err_nodev:
	return ret;
}
EXPORT_SYMBOL_GPL(sec_vib_hqm_register);

int sec_vib_hqm_unregister(struct sec_vib_hqm_drvdata *ddata)
{
	if (!ddata || !ddata->is_registered) {
		pr_info("%s: sec_vib_hqm not registered, just return\n", __func__);
		return -ENODEV;
	}

	sysfs_remove_group(&ddata->to_dev->kobj, &vib_hqm_sys_attr_group);

	dev_set_drvdata(ddata->to_dev, NULL);
	device_destroy(ddata->to_class, MKDEV(0, 0));
	class_destroy(ddata->to_class);
	return 0;
}
EXPORT_SYMBOL_GPL(sec_vib_hqm_unregister);

static int sec_vib_hqm_parse_dt(struct platform_device *pdev)
{
	struct device_node *np = pdev->dev.of_node;

	pr_info("%s +++\n", __func__);
	if (unlikely(!np)) {
		pr_err("err: could not parse dt node\n");
		return -ENODEV;
	}

	pr_info("%s : done! ---\n", __func__);
	return 0;
}

static int sec_vib_hqm_probe(struct platform_device *pdev)
{
	pr_info("%s +++\n", __func__);

	if (unlikely(sec_vib_hqm_parse_dt(pdev))) {
		pr_err("%s: WARNING!>..parse dt failed\n", __func__);
		return -EINVAL;
	}

	pr_info("%s : done! ---\n", __func__);

	return 0;
}

static const struct of_device_id sec_vib_hqm_id[] = {
	{ .compatible = "sec_vib_hqm" },
	{ }
};

static struct platform_driver sec_vib_hqm_driver = {
	.probe		= sec_vib_hqm_probe,
	.driver		= {
		.name	=  "sec_vib_hqm",
		.owner	= THIS_MODULE,
		.of_match_table = sec_vib_hqm_id,
	},
};

module_platform_driver(sec_vib_hqm_driver);

MODULE_AUTHOR("Samsung electronics <sakshi.kumar@samsung.com>, Samsung vibrator team members");
MODULE_DESCRIPTION("sec_vib_hqm");
MODULE_LICENSE("GPL");
