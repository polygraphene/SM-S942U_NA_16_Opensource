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

#ifndef _SEC_AUDIO_DEBUG_TFA98XX_H
#define _SEC_AUDIO_DEBUG_TFA98XX_H

#if defined(CONFIG_SND_SOC_TFA986X)
int register_tfa98xx_debug_cb(struct snd_soc_component *component);
#else
inline int register_tfa98xx_debug_cb(struct snd_soc_component *component)
{
	return -EACCES;
}
#endif

#endif /*_SEC_AUDIO_DEBUG_TFA98XX_H */