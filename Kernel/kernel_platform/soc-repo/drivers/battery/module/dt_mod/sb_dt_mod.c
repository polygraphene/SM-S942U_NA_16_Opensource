/*
 *  sb_dt_mod.c
 *  Samsung Mobile Battery DT Mod
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/device.h>
#include <linux/workqueue.h>
#include <linux/battery/module/sb_dt_mod.h>

#include "sb_dt_mod_data.h"
#include "sb_dt_mod_of.h"
#include "sb_dt_mod_fw.h"
#include "sb_dt_mod_sysfs.h"
#include "sb_dt_mod_update.h"
#include "sb_dt_mod_log.h"

#define SB_DT_MOD_NAME		"sb-dt-mod"

struct sb_dt_mod {
	struct blocking_notifier_head nb;

	struct data_header *root;

	struct wakeup_source *ws;
	struct delayed_work	work;
};

static void start_dt_work(struct sb_dt_mod *dt_mod, unsigned int delay_ms)
{
	__pm_stay_awake(dt_mod->ws);
	schedule_delayed_work(&dt_mod->work, msecs_to_jiffies(delay_ms));
}

static void update_dt_work(struct work_struct *work)
{
	struct sb_dt_mod *dt_mod =
		container_of(work, struct sb_dt_mod, work.work);
	int ret = 0;

	ret = blocking_notifier_call_chain(&dt_mod->nb, SB_DT_MOD_ACTION_UPDATE, NULL);
	switch (ret) {
	case NOTIFY_DONE:
	case NOTIFY_OK:
		break;
	case NOTIFY_STOP_MASK:
	case NOTIFY_BAD:
	default:
		dt_log("blocking_notifier_call_chain failed, ret = %d\n", ret);
		break;
	}

	dt_log("done\n");
	__pm_relax(dt_mod->ws);
}

static struct sb_dt_mod *get_dt_mod(void)
{
	static struct sb_dt_mod *dt_mod;

	if (dt_mod)
		return dt_mod;

	dt_mod = kzalloc(sizeof(struct sb_dt_mod), GFP_KERNEL);
	if (!dt_mod)
		return NULL;

	dt_mod->ws = wakeup_source_register(NULL, SB_DT_MOD_NAME);
	if (!dt_mod->ws)
		goto err_reg_ws;

	dt_mod->root = NULL;
	BLOCKING_INIT_NOTIFIER_HEAD(&dt_mod->nb);
	INIT_DELAYED_WORK(&dt_mod->work, update_dt_work);

	return dt_mod;

err_reg_ws:
	kfree(dt_mod);
	dt_mod = NULL;
	return NULL;
}

static int show_dt_mod_sysfs(struct sb_dt_mod *dt_mod, char *buf, int size)
{
	if (IS_ERR(dt_mod->root))
		return scnprintf(buf, size, "Error = %ld\n", PTR_ERR(dt_mod->root));

	return print_data(dt_mod->root, 0, buf, 0, size);
}

static int store_dt_mod_sysfs(struct sb_dt_mod *dt_mod, const char *buf, int count)
{
	char path[MAX_DT_PATH] = { 0, };

	if (sscanf(buf, "%s\n", path) != 1)
		return -EINVAL;

	if (!IS_ERR(dt_mod->root))
		free_data(dt_mod->root);

	dt_mod->root = load_dt_fw(path);
	if (IS_ERR(dt_mod->root)) {
		dt_log("Failed to load fw, ret = %ld\n", PTR_ERR(dt_mod->root));
	} else {
		int ret = 0;

		ret = update_dt_data(dt_mod->root);
		dt_log("Update dt data, ret = %d\n", ret);
		if (ret > 0)
			start_dt_work(dt_mod, 1000);
	}

	return count;
}

int sb_dt_mod_reg_notifier(struct notifier_block *nb, dt_nb_handler handler, int priority)
{
	struct sb_dt_mod *dt_mod = NULL;
	int ret;

	if (!nb || !handler)
		return -EINVAL;

	dt_mod = get_dt_mod();
	if (!dt_mod) {
		dt_log("Failed to get dt mod\n");
		return -ESRCH;
	}

	nb->notifier_call = handler;
	nb->priority = priority;
	ret = blocking_notifier_chain_register(&dt_mod->nb, nb);
	if (ret < 0) {
		dt_log("Failed to register notifier, ret = %d\n", ret);
		return ret;
	}

	if (IS_ERR(dt_mod->root)) {
		dt_mod->root = load_dt_fw(DT_MOD_FW_PATH);
		if (IS_ERR(dt_mod->root)) {
			dt_log("Failed to load fw, ret = %ld\n", PTR_ERR(dt_mod->root));
			ret = PTR_ERR(dt_mod->root);
			goto err_get_dt;
		}

		ret = update_dt_data(dt_mod->root);
		dt_log("Update dt data, ret = %d\n", ret);
		if (ret <= 0)
			goto err_update_dt;
	}

	ret = nb->notifier_call(nb, SB_DT_MOD_ACTION_UPDATE, NULL);

err_update_dt:
err_get_dt:
	return ret;
}
EXPORT_SYMBOL(sb_dt_mod_reg_notifier);

static int __init sb_dt_mod_init(void)
{
	struct sb_dt_mod *dt_mod = NULL;

	dt_mod = get_dt_mod();
	if (!dt_mod) {
		dt_log("Failed to create dt mod\n");
		return -ENOMEM;
	}

	dt_mod->root = load_dt_fw(DT_MOD_FW_PATH);
	if (IS_ERR(dt_mod->root))
		dt_log("Failed to load fw, ret = %ld\n", PTR_ERR(dt_mod->root));
	else
		dt_log("Update dt data, ret = %d\n", update_dt_data(dt_mod->root));

	create_dt_sysfs(dt_mod, show_dt_mod_sysfs, store_dt_mod_sysfs);
	dt_log("Initialized\n");
	return 0;
}
module_init(sb_dt_mod_init);

static void __exit sb_dt_mod_exit(void)
{
	dt_log("Exit\n");
}
module_exit(sb_dt_mod_exit);

MODULE_DESCRIPTION("Samsung Battery DT Mod");
MODULE_AUTHOR("Samsung Electronics");
MODULE_LICENSE("GPL");
