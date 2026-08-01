/*
 *  sb_dt_mod_dummy.c
 *  Samsung Mobile Battery DT Mod Dummy
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/battery/module/sb_dt_mod.h>

#define SB_DT_MOD_NAME		"sb-dt-mod-dummy"
#define dt_log(str, ...)	pr_err("[%s]:%s: "str, SB_DT_MOD_NAME, __func__, ##__VA_ARGS__)

int sb_dt_mod_reg_notifier(struct notifier_block *nb, dt_nb_handler handler, int priority)
{
	dt_log("Unsupported!!\n");
	return (-12345);
}
EXPORT_SYMBOL(sb_dt_mod_reg_notifier);

static int __init sb_dt_mod_dummy_init(void)
{
	dt_log("Init\n");
	return 0;
}
module_init(sb_dt_mod_dummy_init);

static void __exit sb_dt_mod_dummy_exit(void)
{
	dt_log("Exit\n");
}
module_exit(sb_dt_mod_dummy_exit);

MODULE_DESCRIPTION("Samsung Battery DT Mod Dummy");
MODULE_AUTHOR("Samsung Electronics");
MODULE_LICENSE("GPL");
