/*
 * sb_dt_mod_update.h
 * Samsung Mobile Battery DT Mod Update Header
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

#ifndef __SB_DT_MOD_UPDATE_H
#define __SB_DT_MOD_UPDATE_H __FILE__

#include <linux/err.h>

struct data_header;
int update_dt_data(struct data_header *root);

#endif /* __SB_DT_MOD_UPDATE_H */
