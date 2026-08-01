/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2024, The Linux Foundation. All rights reserved.
 * Copyright (c) 2024-2025 Samsung Electronics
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
#include "sec_audio_debug_tas25xx.h"
#include "codecs/tas25xx/inc/tas25xx-regmap.h"
#include "codecs/tas25xx/inc/tas25xx.h"

struct tas25xx_priv *rx_priv;

int get_tas25xx_amp_status(int amp_id)
{
	int power = 0, mode = 0, init = 0;
	int ret = OFF_STATUS;

	if (!rx_priv)
		return -EINVAL;

	if (rx_priv->platform_data->regmap[amp_id] == NULL) {
		pr_err("%s: regmap is NULL\n", __func__);
		return -EINVAL;
	}

	rx_priv->read(rx_priv, amp_id, TAS25XX_REG_POWER, &power);
	rx_priv->read(rx_priv, amp_id, TAS25XX_REG_MODE, &mode);
	rx_priv->read(rx_priv, amp_id, TAS25XX_REG_INIT, &init);

	if (power == 0x0 && init == 0x84) {
		if(mode == 0xc0) {
			sdp_info_print("%s AMP OK\n", (amp_id == 0) ? ("RCV") : ("SPK"));
			ret = NORMAL_STATUS;
		} else {
			sdp_info_print("%s AMP NG\n", (amp_id == 0) ? ("RCV") : ("SPK"));
			ret= ABNORMAL_STATUS;
		}
	} else if (power == 0x1 || power == 0x2) {
		sdp_info_print("%s AMP OFF\n", (amp_id == 0) ? ("RCV") : ("SPK"));
		ret = OFF_STATUS;
	} else {
		sdp_info_print("%s AMP NG\n", (amp_id == 0) ? ("RCV") : ("SPK"));
		ret = ABNORMAL_STATUS;
	}

	return ret;
}
EXPORT_SYMBOL(get_tas25xx_amp_status);

int get_tas25xx_amp_reg_dump(int num_amp)
{
	char str[STRING_BUFFER_SIZE + 1];
	int i, pos;
	int amp_id;
	int reg_val;

	if (!rx_priv)
		return -EINVAL;

	for (amp_id = 0; amp_id < num_amp; amp_id++) {
		if (rx_priv->platform_data->regmap[amp_id] == NULL) {
			pr_err("%s: regmap is NULL\n", __func__);
			return -EINVAL;
		}
	}

	for (amp_id = 0 ; amp_id < num_amp; amp_id++) {
		pos = 0;
		str[0] = '\0';

		sdp_info_print("AMP:REG:CHANNEL : %d\n", amp_id);
		pr_info("%s: AMP:REG:CHANNEL : %d\n", __func__, amp_id);

		rx_priv->read(rx_priv, amp_id, TAS25XX_REG_POWER, &reg_val);
		sprintf(&str[pos++ * 8], "%04X:%02X ", TAS25XX_REG_POWER, reg_val);

		rx_priv->read(rx_priv, amp_id, TAS25XX_REG_MODE, &reg_val);
		sprintf(&str[pos++ * 8], "%04X:%02X ", TAS25XX_REG_MODE, reg_val);

		rx_priv->read(rx_priv, amp_id, TAS25XX_REG_INIT, &reg_val);
		sprintf(&str[pos++ * 8], "%04X:%02X ", TAS25XX_REG_INIT, reg_val);

		rx_priv->read(rx_priv, amp_id, TAS25XX_REG_TDM, &reg_val);
		sprintf(&str[pos++ * 8], "%04X:%02X ", TAS25XX_REG_TDM, reg_val);

		for (i = 0; i < TAS25XX_REG_ADC_INDEX; i++) {
			rx_priv->read(rx_priv, amp_id, i + TAS25XX_REG_ADC, &reg_val);
			sprintf(&str[pos++ * 8], "%04X:%02X ", i + TAS25XX_REG_ADC, reg_val);
		}

		rx_priv->read(rx_priv, amp_id, i + TAS25XX_REG_NG_LP, &reg_val);
		sprintf(&str[pos * 8], "%04X:%02X ", TAS25XX_REG_NG_LP, reg_val);

		sdp_info_print("%s\n", str);
		pr_info("%s: %s\n", __func__, str);
	}

	return 0;
}
EXPORT_SYMBOL(get_tas25xx_amp_reg_dump);

int register_tas25xx_debug_cb(struct snd_soc_component *component)
{
	if (!component)
		return -EINVAL;

	dev_info(component->dev, "%s\n", __func__);

	rx_priv = snd_soc_component_get_drvdata(component);
	if (!rx_priv)
		return -EINVAL;

	audio_register_status_cb(get_tas25xx_amp_status);
	audio_register_reg_dump_cb(get_tas25xx_amp_reg_dump);	

	return 0;
}
EXPORT_SYMBOL_GPL(register_tas25xx_debug_cb);

MODULE_DESCRIPTION("Samsung Electronics Audio Debug Driver");
MODULE_LICENSE("GPL");
