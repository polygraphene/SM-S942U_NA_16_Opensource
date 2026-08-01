/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 20204, The Linux Foundation. All rights reserved.
*/

#ifndef __MACHINE_DEFECT_DETECTOR_H__
#define __MACHINE_DEFECT_DETECTOR_H__

enum amp_result {
    NOT_SUPPORTED = -1,
    INIT_FAIL = 0,
    INIT_SUCCESS = 1,
};

void check_snd_component(struct snd_soc_card *card, int max_defer_count);

#if defined(CONFIG_SND_SOC_TAS25XX)
int register_tas25xx_amp_callback(void);
#else
static inline int register_tas25xx_amp_callback(void)
{
	return -EACCES;
}
#endif

#if defined(CONFIG_SND_SOC_TFA986X)
int register_tfa98xx_amp_callback(void);
#else
static inline int register_tfa98xx_amp_callback(void)
{
	return -EACCES;
}
#endif

#endif

