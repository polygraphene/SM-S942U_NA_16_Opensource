/*
 * sb_dt_mod_log.h
 * Samsung Mobile Battery DT Mod LOG Header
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

#ifndef __SB_DT_MOD_LOG_H
#define __SB_DT_MOD_LOG_H __FILE__

#define dt_log(str, ...)	pr_info("[dt-mod]:%s: "str, __func__, ##__VA_ARGS__)
#define dt_dbg(str, ...)	pr_debug("[dt-mod]:%s: "str, __func__, ##__VA_ARGS__)

#endif /* __SB_DT_MOD_LOG_H */
