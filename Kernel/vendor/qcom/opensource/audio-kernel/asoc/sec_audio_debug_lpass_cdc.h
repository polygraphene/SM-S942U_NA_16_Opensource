/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2025, The Linux Foundation. All rights reserved.
 * Copyright (c) 2025 Samsung Electronics
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
 */

#ifndef _SEC_AUDIO_DEBUG_LPASS_CDC_H
#define _SEC_AUDIO_DEBUG_LPASS_CDC_H

#define CLK_OFF 0x00
#define CLK_DIV_2 0x01  /* 9.6Mhz/2 = 4.8Mhz */
#define CLK_DIV_3 0x03  /* 9.6Mhz/3 = 3.2Mhz */
#define CLK_DIV_4 0x05  /* 9.6Mhz/4 = 2.4Mhz */
#define CLK_DIV_6 0x07  /* 9.6Mhz/6 = 1.6Mhz */
#define CLK_DIV_8 0x09  /* 9.6Mhz/8 = 1.2Mhz */
#define CLK_DIV_16 0x0b /* 9.6Mhz/16 = 600Khz */

#define RESET_ALL_DMICS 0x80
#define DMIC_ACTIVE 0x00

#if defined(CONFIG_SEC_AUDIO_DEBUG)
int register_lpass_cdc_debug_cb(struct snd_soc_component *component);
#else
inline int register_lpass_cdc_debug_cb(struct snd_soc_component *component);
{
	return -EACCES;
}
#endif

#endif /*_SEC_AUDIO_DEBUG_LPASS_CDC_H */

