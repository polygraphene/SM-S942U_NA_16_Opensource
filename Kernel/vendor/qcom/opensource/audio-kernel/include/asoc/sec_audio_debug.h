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
#ifndef _SEC_AUDIO_DEBUG_H
#define _SEC_AUDIO_DEBUG_H

#include <sound/soc.h>

#define LOG_COUNT 15
#define STRING_COUNT 8
#define REGDUMP_PRINT_STRIDE 4
#define STRING_BUFFER_SIZE STRING_COUNT * LOG_COUNT
#define MAX_CHANNEL_NUM 4
#define TX_INFO_PARAM_NUM 7
#define RX_INFO_PARAM_NUM 2

enum {
	OFF_STATUS,
	NORMAL_STATUS,
	ABNORMAL_STATUS,
	NA_STATUS
};

struct _tx_debug_info {
	int num_mic;
	bool bias_enable;
	int config_status;
	bool dmic_clk_enable[MAX_CHANNEL_NUM];
	int dmic_status[MAX_CHANNEL_NUM];
	int (*get_codec_config_status)(void);
	int (*get_codec_dmic_status)(int ch);
	int (*get_codec_reg_dump)(int startReg, int endReg);
};

struct _rx_debug_info {
	int num_amp;
	bool rx_playback_mute;
	bool rx_feedback_mute;
	int amp_status[MAX_CHANNEL_NUM];
	int (*get_amp_status)(int amp_id);
	int (*get_amp_reg_dump)(int num_amp);
};

#if defined(CONFIG_SEC_AUDIO_DEBUG)
void sec_audio_debug_codec_micbias_enable(bool enable);
void sec_audio_debug_codec_mic_clk_enable(bool enable, int dmic);
void sec_audio_debug_rx_mute_control_info(int stream, int mute);
int sec_audio_debug_get_amp_status(int amp_id);

int audio_register_tx_config_status_cb(int (*codec_cfg_status) (void));
int audio_register_tx_dmic_status_cb(int (*codec_dmic_status) (int ch));
int audio_register_tx_reg_dump_cb(int (*codec_reg_dump) (int startReg, int endReg));
int audio_register_status_cb(int (*amp_status) (int amp_id));
int audio_register_reg_dump_cb(int (*amp_reg_dump) (int num_amp));
#else
inline void sec_audio_debug_codec_micbias_enable(bool enable)
{
}

inline void sec_audio_debug_codec_mic_clk_enable(bool enable, int dmic)
{
}

inline void sec_audio_debug_rx_mute_control_info(int stream, int mute)
{
}

inline int sec_audio_debug_get_amp_status(int amp_id)
{
	return -EACCES;
}

inline int audio_register_tx_config_status_cb(int (*codec_cfg_status) (void))
{
	return -EACCES;
}

inline int audio_register_tx_dmic_status_cb(int (*codec_dmic_status) (int ch));
{
	return -EACCES;
}

inline int audio_register_tx_reg_dump_cb(int (*codec_reg_dump) (int startReg, int endReg))
{
	return -EACCES;
}

inline int audio_register_status_cb(int (*amp_status) (int amp_id))
{
	return -EACCES;
}

inline int audio_register_reg_dump_cb(int (*amp_reg_dump) (int num_amp))
{
	return -EACCES;
}
#endif

#endif /*_SEC_AUDIO_DEBUG_H */