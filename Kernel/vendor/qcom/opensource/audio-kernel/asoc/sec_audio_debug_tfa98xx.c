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

#include <linux/init.h>
#include <linux/err.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/time.h>
#include <linux/printk.h>
#include <linux/wait.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <linux/delay.h>
#include <sound/core.h>
#include <sound/soc.h>
#include <sound/soc-dapm.h>
#include <sound/pcm.h>
#include <asoc/snd_debug_proc.h>
#include <asoc/sec_audio_debug.h>
#include "sec_audio_debug_tfa98xx.h"

int get_tfa98xx_amp_status(int amp_id)
{
	/* TBD */
	return 0;
}
EXPORT_SYMBOL(get_tfa98xx_amp_status);

int get_tfa98xx_amp_reg_dump(int num_amp)
{
	/* TBD */
	return 0;
}
EXPORT_SYMBOL(get_tfa98xx_amp_reg_dump);

int register_tfa98xx_debug_cb(struct snd_soc_component *component)
{
	dev_info(component->dev, "%s\n", __func__);

	if (!component)
		return -EINVAL;

	/* TBD */
	audio_register_status_cb(get_tfa98xx_amp_status);
	audio_register_reg_dump_cb(get_tfa98xx_amp_reg_dump);	

	return 0;
}
EXPORT_SYMBOL_GPL(register_tfa98xx_debug_cb);

MODULE_DESCRIPTION("Samsung Electronics Audio Debug Driver");
MODULE_LICENSE("GPL");
