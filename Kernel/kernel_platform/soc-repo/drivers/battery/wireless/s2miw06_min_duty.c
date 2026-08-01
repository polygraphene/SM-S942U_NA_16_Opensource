/*
 *  mfc_min_duty.c
 *  Samsung Mobile MFC Min Duty Module
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/of.h>
#include <linux/slab.h>
#include <linux/mutex.h>
#include <linux/device.h>
#include <linux/module.h>

#include <linux/battery/sb_wireless.h>
#include <dt-bindings/battery/sec-battery.h>

#include "s2miw06_min_duty.h"
#include "s2miw06_charger.h"

#define min_duty_log(str, ...) pr_info("[MFC-MIN-DUTY]:%s: "str, __func__, ##__VA_ARGS__)

struct mfc_min_duty {
	struct device *parent;
	mfc_set_min_duty cb_func;

	struct mutex lock;
	struct delayed_work work;
	struct wakeup_source *ws;

	unsigned int def_min_duty;
	unsigned int set_min_duty;
	unsigned int now_min_duty;
	bool rx_is_connected;
};

static void _cancel_work(struct mfc_min_duty *min_duty)
{
	cancel_delayed_work(&min_duty->work);
	__pm_relax(min_duty->ws);
}

static void _start_work(struct mfc_min_duty *min_duty)
{
	struct mfc_charger_data *charger = dev_get_drvdata(min_duty->parent);

	__pm_stay_awake(min_duty->ws);
	queue_delayed_work(charger->wqueue, &min_duty->work, msecs_to_jiffies(5000));
}

static unsigned int get_min_duty(struct mfc_min_duty *min_duty)
{
	if (min_duty->rx_is_connected)
		return MIN_DUTY_SETTING_30_DATA;

	return (min_duty->set_min_duty > 0) ?
		min_duty->set_min_duty : min_duty->def_min_duty;
}

static int set_min_duty(struct mfc_min_duty *min_duty)
{
	int ret = 0;
	unsigned int new_min_duty = 0;

	new_min_duty = get_min_duty(min_duty);
	min_duty_log("set min duty %d --> %d\n", min_duty->now_min_duty, new_min_duty);

	if (min_duty->now_min_duty != new_min_duty)
		ret = min_duty->cb_func(min_duty->parent, new_min_duty);

	if (ret >= 0)
		min_duty->now_min_duty = new_min_duty;

	return ret;
}

static void min_duty_work(struct work_struct *work)
{
	struct mfc_min_duty *min_duty = container_of(work, struct mfc_min_duty, work.work);
	int ret = 0;

	min_duty_log("\n");

	mutex_lock(&min_duty->lock);
	min_duty->rx_is_connected = false;
	ret = set_min_duty(min_duty);
	mutex_unlock(&min_duty->lock);

	__pm_relax(min_duty->ws);
}

struct mfc_min_duty *s2miw06_mfc_min_duty_init(struct device *dev, unsigned int default_min_duty, mfc_set_min_duty cb_func)
{
	struct mfc_min_duty *min_duty;

	if (IS_ERR_OR_NULL(dev) ||
		(cb_func == NULL))
		return ERR_PTR(-EINVAL);

	min_duty = kzalloc(sizeof(struct mfc_min_duty), GFP_KERNEL);
	if (!min_duty)
		return ERR_PTR(-ENOMEM);

	min_duty->ws = wakeup_source_register(NULL, "mfc_min_duty_ws");
	if (!min_duty->ws) {
		kfree(min_duty);
		return ERR_PTR(-1);
	}

	mutex_init(&min_duty->lock);
	INIT_DELAYED_WORK(&min_duty->work, min_duty_work);

	min_duty->parent = dev;
	min_duty->cb_func = cb_func;
	min_duty->def_min_duty = default_min_duty;
	min_duty->set_min_duty = 0;
	min_duty->now_min_duty = 0;
	min_duty->rx_is_connected = false;

	return min_duty;
}
EXPORT_SYMBOL(s2miw06_mfc_min_duty_init);

int s2miw06_mfc_min_duty_reset(struct mfc_min_duty *min_duty)
{
	int ret = 0;

	if (IS_ERR_OR_NULL(min_duty))
		return -EINVAL;

	_cancel_work(min_duty);

	mutex_lock(&min_duty->lock);
	min_duty->set_min_duty = 0;
	min_duty->now_min_duty = 0;
	min_duty->rx_is_connected = false;

	ret = set_min_duty(min_duty);
	mutex_unlock(&min_duty->lock);

	return ret;
}
EXPORT_SYMBOL(s2miw06_mfc_min_duty_reset);

int s2miw06_mfc_min_duty_set_rx_connect(struct mfc_min_duty *min_duty, bool is_connected)
{
	int ret = 0;

	if (IS_ERR_OR_NULL(min_duty))
		return -EINVAL;

	_cancel_work(min_duty);

	mutex_lock(&min_duty->lock);
	min_duty->rx_is_connected = is_connected;
	ret = set_min_duty(min_duty);

	if (min_duty->rx_is_connected)
		_start_work(min_duty);
	mutex_unlock(&min_duty->lock);

	return ret;
}
EXPORT_SYMBOL(s2miw06_mfc_min_duty_set_rx_connect);

int s2miw06_mfc_min_duty_set(struct mfc_min_duty *min_duty, unsigned int value)
{
	int ret = 0;

	if (IS_ERR_OR_NULL(min_duty))
		return -EINVAL;

	mutex_lock(&min_duty->lock);
	min_duty->set_min_duty = value;
	ret = set_min_duty(min_duty);
	mutex_unlock(&min_duty->lock);

	return ret;
}
EXPORT_SYMBOL(s2miw06_mfc_min_duty_set);
