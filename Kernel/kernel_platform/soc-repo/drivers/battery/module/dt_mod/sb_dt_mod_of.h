/*
 * sb_dt_mod_of.h
 * Samsung Mobile Battery DT Mod OF Header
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

#ifndef __SB_DT_MOD_OF_H
#define __SB_DT_MOD_OF_H __FILE__

#include <linux/of.h>
#include <linux/err.h>

#define find_of_node_by_name(np, name)	of_find_node_by_name(np, name)
#define find_of_property(np, name)		of_find_property(np, name, NULL)

#define add_of_property(np, prop)		of_add_property(np, prop)
#define remove_of_property(np, prop)	of_remove_property(np, prop)

/*
 * Error: 'of_update_property()' is not exported via EXPORT_SYMBOL or EXPORT_SYMBOL_GPL,
 * leading to an "undefined reference" during module compilation.
 */
#define update_of_property(np, prop)	of_add_property(np, prop)

struct property *create_of_property(char *name, void *value, int length);

#endif /* __SB_DT_MOD_OF_H */
