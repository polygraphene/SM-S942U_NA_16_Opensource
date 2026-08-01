// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2024, The Linux Foundation. All rights reserved.
 */

#include <linux/delay.h>
#include <sound/soc.h>
#include <asoc/sec_audio_sysfs.h>
#include <asoc/snd_debug_proc.h>
#include "machine_defect_detector.h"
#if IS_ENABLED(CONFIG_SEC_ABC)
#include <linux/sti/abc_common.h>
#endif
#if defined(CONFIG_SND_SOC_TAS25XX)
#include "codecs/tas25xx/inc/tas25xx-ext.h"
#endif
#if defined(CONFIG_SND_SOC_TFA986X)
#include "codecs/tfa986x/inc/tfa_ext.h"
#endif

#define SEND_AMP_I2C_ERR_EVENT() \
    do { \
        if (IS_ENABLED(CONFIG_SEC_ABC)) { \
            if (IS_ENABLED(CONFIG_SEC_FACTORY)) { \
                sec_abc_send_event("MODULE=audio@INFO=spk_amp"); \
            } else { \
                sec_abc_send_event("MODULE=audio@WARN=spk_amp"); \
            } \
        } \
    } while (0)

static int defer_count;
static const struct snd_soc_dai_link_component dummy_compononet = {
	.name = "snd-soc-dummy",
	.dai_name = "snd-soc-dummy-dai",
};

/**
 * @brief Replace missing codec components with dummy in dailinks
 * @param card Pointer to sound card structure
 * @param replace Flag to enable/disable dummy replacement
 * Iterates through all codec components. If DAI not found, logs error.
 * If replace is true, updates component to dummy values.
 */
static void change_snd_card_dailinks(struct snd_soc_card *card, bool replace)
{
	struct snd_soc_dai *dai = NULL;
	int i, j;

	sdp_boot_print("%s\n", __func__);
	pr_info("%s\n", __func__);

	for (i = 0; i < card->num_links; i++) {
		for (j = 0; j < card->dai_link[i].num_codecs; j++) {
			dai = snd_soc_find_dai(&card->dai_link[i].codecs[j]);
			if (!dai) {
				sdp_boot_print("%s: CANNOT find dai %s\n",
					__func__, card->dai_link[i].codecs[j].name);
				pr_info("%s: CANNOT find dai %s\n",
					__func__, card->dai_link[i].codecs[j].name);
				if (replace) {
					sdp_boot_print("%s: Change codec_dai of %s to DUMMY\n",
						__func__, card->dai_link[i].name);
					pr_info("%s: Change codec_dai of %s to DUMMY\n",
						__func__, card->dai_link[i].name);
					if (card->dai_link[i].codecs[j].name == NULL)
						card->num_of_dapm_routes = 0;
					card->dai_link[i].codecs[j].of_node = NULL;
					card->dai_link[i].codecs[j].name =
						dummy_compononet.name;
					card->dai_link[i].codecs[j].dai_name =
						dummy_compononet.dai_name;
					card->dai_link[i].init = NULL;
				}
			}
		}
	}
}

/**
 * @brief Check defer count and trigger component replacement
 * @param card Pointer to sound card structure
 * @param stage1 Threshold for first defer stage (logging only)
 * @param stage2 Threshold for second defer stage (logging + replacement)
 * Increments defer_count, sleeps to prevent race conditions.
 * At stage1: log missing DAIs without replacement.
 * At stage2: log and replace missing DAIs with dummy.
 */
void check_snd_component(struct snd_soc_card *card, int max_defer_count)
{
	int stage1 = max_defer_count - 4;
	int stage2 = max_defer_count;

	defer_count++;
	usleep_range(1000, 1010);

	if (defer_count > stage1 && defer_count < stage2) {
		usleep_range(5000, 5010);
		change_snd_card_dailinks(card, false);
	} else if (defer_count >= stage2) {
		change_snd_card_dailinks(card, true);
	}
}

static int get_amp_init_status(enum amp_id id)
{
	pr_info("%s(%d)\n", __func__, id);

#if defined(CONFIG_SND_SOC_TAS25XX)
	return (tas25xx_get_state(id) > 0) ? INIT_SUCCESS : INIT_FAIL;
#elif defined(CONFIG_SND_SOC_TFA986X)
	return INIT_SUCCESS;
#else
	return NOT_SUPPORTED;
#endif
}

#if defined(CONFIG_SND_SOC_TAS25XX)
static void report_tas_amp_i2c_fail(uint32_t i2caddr)
{
	pr_info("%s(%x)\n", __func__, i2caddr);
	send_amp_i2c_fail_ev((i2caddr == 0x49) ? 0 : (i2caddr == 0x48) ? 1 : -1);
	SEND_AMP_I2C_ERR_EVENT();
}

int register_tas25xx_amp_callback(void)
{
	pr_info("%s()\n", __func__);
	tas25xx_register_i2c_error_callback(report_tas_amp_i2c_fail);
	audio_register_ready_cb(get_amp_init_status);
	return 0;
}
#endif

#if defined(CONFIG_SND_SOC_TFA986X)
static int report_tfa_amp_i2c_fail(int addr, int err, int rw, int cnt)
{
	pr_info("%s(%x)\n", __func__, addr);
	SEND_AMP_I2C_ERR_EVENT();
	return 0;
}

int register_tfa98xx_amp_callback(void)
{
	pr_info("%s()\n", __func__);
	tfa_i2c_err_register(report_tfa_amp_i2c_fail);
	audio_register_ready_cb(get_amp_init_status);
	return 0;
}
#endif
