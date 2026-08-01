/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2024, The Linux Foundation. All rights reserved.
 */
/*
 *  sec_audio_debug.c
 *
 *  Copyright (c) 2024 Samsung Electronics
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
 *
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
#include "codecs/lpass-cdc/lpass-cdc.h"
#include "codecs/lpass-cdc/lpass-cdc-registers.h"
#include "codecs/lpass-cdc/lpass-cdc-clk-rsc.h"
#include "codecs/lpass-cdc/internal.h"
#include <asoc/snd_debug_proc.h>
#include <asoc/sec_audio_debug.h>
#include "sec_audio_debug_lpass_cdc.h"

struct lpass_cdc_priv *tx_priv;

int get_lpass_cdc_cfg_status(void)
{
	int status = ABNORMAL_STATUS;
	int dmic_cfg = 0;

	if (!tx_priv || !tx_priv->regmap) {
		pr_err("%s: tx_priv or regmap is NULL\n",
			__func__);
		return -EINVAL;
	}

	regmap_read(tx_priv->regmap,
		LPASS_CDC_VA_TOP_CSR_DMIC_CFG , &dmic_cfg);

	switch (dmic_cfg) {
	case DMIC_ACTIVE:
		status = NORMAL_STATUS;
		break;
	case RESET_ALL_DMICS:
		status = OFF_STATUS;
		break;
	default:
		pr_err("%s: invalid dmic configuration 0x%02X\n",
			__func__, dmic_cfg);
		break;
	}

	return status;
}

int get_lpass_cdc_dmic_status(int ch)
{
	int status = ABNORMAL_STATUS;
	int dmic_cfg = 0;
	int dmic_ctl = 0;

	if (!tx_priv || !tx_priv->regmap) {
		pr_err("%s: tx_priv or regmap is NULL\n",
			__func__);
		return -EINVAL;
	}

	regmap_read(tx_priv->regmap,
		LPASS_CDC_VA_TOP_CSR_DMIC_CFG , &dmic_cfg);
	regmap_read(tx_priv->regmap,
		LPASS_CDC_VA_TOP_CSR_DMIC0_CTL + (ch*4) , &dmic_ctl);

	switch (dmic_cfg) {
	case DMIC_ACTIVE:
		if ((dmic_ctl == CLK_DIV_3) || 
		    (dmic_ctl == CLK_DIV_4) ||
		    (dmic_ctl == CLK_DIV_16)) {
			status = NORMAL_STATUS;
		}
		else if (dmic_ctl == CLK_OFF) {
			status = OFF_STATUS;
		}
		break;
	case RESET_ALL_DMICS:
		status = OFF_STATUS;
		break;
	default:
		pr_err("%s: invalid dmic configuration 0x%02X\n",
			__func__, dmic_cfg);
		break;
	}

	return status;
}

int get_lpass_cdc_reg_dump(int startReg, int endReg) 
{
	int i, pos = 0;
	int ret = 0;
	unsigned	int reg_val = 0;
	char str[STRING_BUFFER_SIZE + 1];

	if (!tx_priv || !tx_priv->regmap) {
		pr_err("%s: tx_priv or regmap is NULL\n",
			__func__);
		return -EINVAL;
	}

	sdp_info_print("%s\n", 
		(startReg == TX_START_OFFSET) ? ("TX REG") : ("VA REG"));
	pr_info("%s: %s\n", __func__,
		(startReg == TX_START_OFFSET) ? ("TX REG") : ("VA REG"));

	for (i = startReg; i <= endReg; i += REGDUMP_PRINT_STRIDE) {
		ret = regmap_read(tx_priv->regmap, i, &reg_val);
		if (ret != 0)
			continue;

		sprintf(&str[pos * 8], "%04X:%02X ", i, reg_val);

		if (pos == LOG_COUNT - 1) {
			sdp_info_print("%s\n", str);
			pr_info("%s: %s\n", __func__, str);
			pos = 0;
			str[0] = '\0';
		} else {
			pos++;
		}

		if (i == endReg) {
			sdp_info_print("%s\n", str);
			pr_info("%s: %s\n", __func__, str);
		}
	}

	return 0;
}

int register_lpass_cdc_debug_cb(struct snd_soc_component *component)
{
	pr_info("%s\n", __func__);

	if (!component)
		return -EINVAL;

	tx_priv = snd_soc_component_get_drvdata(component);
	if (!tx_priv)
		return -EINVAL;

	if (!(of_device_is_compatible(tx_priv->dev->of_node, "qcom,lpass-cdc"))) {
		pr_err("%s: invalid codec\n", __func__);
		return -EINVAL;
	}

	audio_register_tx_config_status_cb(get_lpass_cdc_cfg_status);
	audio_register_tx_dmic_status_cb(get_lpass_cdc_dmic_status);
	audio_register_tx_reg_dump_cb(get_lpass_cdc_reg_dump);

	return 0;
}
EXPORT_SYMBOL(register_lpass_cdc_debug_cb);

MODULE_DESCRIPTION("Samsung Electronics Audio Debug Driver");
MODULE_LICENSE("GPL");
