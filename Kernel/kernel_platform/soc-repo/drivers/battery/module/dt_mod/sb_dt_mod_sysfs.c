/*
 *  sb_dt_mod_sysfs.c
 *  Samsung Mobile Battery DT Mod Sysfs
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/power_supply.h>

#include "sb_dt_mod_sysfs.h"

#define SB_DT_MOD_ATTR_NAME		"dt_mod"

struct dt_mod_sysfs {
	struct notifier_block psy_nb;
	bool state;

	struct sb_dt_mod *dt_mod;
	show_dt_sysfs show;
	store_dt_sysfs store;
};

static ssize_t show_attrs(struct device *, struct device_attribute *, char *);
static ssize_t store_attrs(struct device *,	struct device_attribute *, const char *, size_t);
static struct dev_ext_attribute dt_mod_attr = {
	.attr = {
		.attr = {
			.name = SB_DT_MOD_ATTR_NAME,
			.mode = 0664,
		},
		.show = show_attrs,
		.store = store_attrs,
	}
};

static ssize_t show_attrs(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct dev_ext_attribute *ext_attr = container_of(attr, struct dev_ext_attribute, attr);
	struct dt_mod_sysfs *sysfs = ext_attr->var;

	return sysfs->show(sysfs->dt_mod, buf, PAGE_SIZE);
}

static ssize_t store_attrs(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	struct dev_ext_attribute *ext_attr = container_of(attr, struct dev_ext_attribute, attr);
	struct dt_mod_sysfs *sysfs = ext_attr->var;

	return sysfs->store(sysfs->dt_mod, buf, count);
}

static int psy_nb_handler(struct notifier_block *nb, unsigned long action, void *data)
{
	struct dt_mod_sysfs *sysfs = container_of(nb, struct dt_mod_sysfs, psy_nb);
	struct power_supply *psy = data;

	if (sysfs->state)
		return 0;

	if ((action != PSY_EVENT_PROP_CHANGED) ||
		(psy->desc->type != POWER_SUPPLY_TYPE_BATTERY))
		return 0;

	sysfs->state =
		(device_create_file(&psy->dev, &dt_mod_attr.attr) == 0);
	return 0;
}

int create_dt_sysfs(struct sb_dt_mod *dt_mod, show_dt_sysfs show, store_dt_sysfs store)
{
	struct dt_mod_sysfs *sysfs;

	sysfs = kzalloc(sizeof(struct dt_mod_sysfs), GFP_KERNEL);
	if (!sysfs)
		return -ENOMEM;

	sysfs->state = false;
	sysfs->dt_mod = dt_mod;
	sysfs->show = show;
	sysfs->store = store;

	dt_mod_attr.var = sysfs;

	sysfs->psy_nb.notifier_call = psy_nb_handler;
	sysfs->psy_nb.priority = 1;
	power_supply_reg_notifier(&sysfs->psy_nb);
	return 0;
}
