/*
 * sb_dt_mod.h
 * Samsung Mobile Battery DT Mod Header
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

#ifndef __SB_DT_MOD_H
#define __SB_DT_MOD_H __FILE__

#include <linux/err.h>
#include <linux/notifier.h>

#define SB_DT_MOD_ACTION_UPDATE		0x1
#define SB_DT_MOD_DEFAULT_PRIORITY	0x1

typedef int (*dt_nb_handler)(struct notifier_block *, unsigned long, void *);

int sb_dt_mod_reg_notifier(struct notifier_block *nb, dt_nb_handler handler, int priority);

#endif /* __SB_DT_MOD_H */
