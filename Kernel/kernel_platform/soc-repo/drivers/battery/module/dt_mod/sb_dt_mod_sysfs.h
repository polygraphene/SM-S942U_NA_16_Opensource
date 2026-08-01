/*
 * sb_dt_mod_sysfs.h
 * Samsung Mobile Battery DT Mod Sysfs Header
 *
 * Copyright (C) 2025 Samsung Electronics, Inc.
 *
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef __SB_DT_MOD_SYSFS_H
#define __SB_DT_MOD_SYSFS_H __FILE__

#include <linux/err.h>

struct sb_dt_mod;
typedef int (*show_dt_sysfs)(struct sb_dt_mod *, char *, int);
typedef int (*store_dt_sysfs)(struct sb_dt_mod *, const char *, int);

int create_dt_sysfs(struct sb_dt_mod *dt_mod, show_dt_sysfs show, store_dt_sysfs store);

#endif /* __SB_DT_MOD_SYSFS_H */
