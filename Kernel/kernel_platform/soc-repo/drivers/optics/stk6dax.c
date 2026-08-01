/*
 *  stk6dax.c - Linux kernel modules for sensortek stk6dax
 *  ambient light sensor (driver)
 *
 *  Copyright (C) 2012~2018 Bk, sensortek Inc.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#include <stk6dax.h>
#include <linux/delay.h>

/****************************************************************************************************
* Declaration function
****************************************************************************************************/
static int32_t stk6dax_set_als_thd(struct stk6dax_data *alps_data, uint16_t thd_h, uint16_t thd_l);
void stk6dax_get_data_polling(stk_timer_info *t_info);

#if IS_ENABLED(CONFIG_FLICKER_ANTI_ALIASING)
extern sample_rate_setting sr_table[];
#endif

/****************************************************************************************************
* Declaration Initiation Setting
****************************************************************************************************/
stk6dax_register_table stk6dax_default_register_table[] =
{
    {STK6DAX_REG_ALS01_DGAIN,       (STK6DAX_ALS_DGAIN1024 << STK6DAX_ALS0_DGAIN_SHIFT)  | STK6DAX_ALS_DGAIN1024,       0xFF},
    {STK6DAX_REG_ALS23_DGAIN,       (STK6DAX_ALS_DGAIN1024 << STK6DAX_ALS2_DGAIN_SHIFT)  | STK6DAX_ALS_DGAIN1024,       0xFF},
#ifndef STK_FIFO_ENABLE
    {STK6DAX_REG_IT1,               ((STK6DAX_ALS_IT50 >> 8) & STK6DAX_ALS_IT1_MASK),           0xFF},
    {STK6DAX_REG_IT2,               (STK6DAX_ALS_IT50 & 0xFF),                                  0xFF},
    {STK6DAX_REG_ALS_IT_EXT,        0x00,                                                       0xFF},
#endif
    {STK6DAX_REG_WAIT1,             0x00,                                                       0xFF},
    {STK6DAX_REG_WAIT2,             0x00,                                                       0xFF},
#ifdef STK_ALS_HAGC
    {STK6DAX_REG_AGC1,              0x0F,                                                       0xFF},
    {STK6DAX_REG_AGC2,              0x78,                                                       0xFF},
    {STK6DAX_REG_AGC_SET1,          0x6E,                                                       0xFF},
    {STK6DAX_REG_AGC_SET2,          0xF0,                                                       0xFF},
#endif
#ifdef STK_FIFO_ENABLE
    {STK6DAX_REG_FIFO1,             STK6DAX_FIFO_SEL_STA012_ALS0123,                            0xFF},
    {STK6DAX_REG_IT1,               ((STK_FLICKER_IT >> 8) & STK6DAX_ALS_IT1_MASK),             0xFF},
    {STK6DAX_REG_IT2,               (STK_FLICKER_IT & 0xFF),                                    0xFF},
    {STK6DAX_REG_ALS_IT_EXT,        STK_FLICKER_EXT_IT,                                         0xFF},
#endif
    {STK6DAX_REG_ALS_AGAIN,         0x00,                                                       0xFF},
    {0x4F,                          0x6E,                                                       0xFF},
    {0x50,                          0x02,                                                       0xFF},
    {STK6DAX_REG_FIFO_STA_SEL,      0x07,                                                       0x07},
    {0xAB,                          0x40,                                                       0xFF},
    {0xF1,                          0x01,                                                       0xFF},
    {0xB2,                          0x10,                                                       0xFF},
    {0xB4,                          0x10,                                                       0xFF},
};

uint8_t stk6dax_pid_list[] = {0x40};

uint32_t stk6dax_power(uint32_t base, uint32_t exp)
{
	uint32_t result = 1;

	while (exp)
	{
		if (exp & 1)
			result *= base;

		exp >>= 1;
		base *= base;
	}

	return result;
}

/****************************************************************************************************
* stk6dax.c API
****************************************************************************************************/
int32_t stk6dax_request_registry(struct stk6dax_data *alps_data)
{
	uint32_t FILE_SIZE = sizeof(stk6dax_cali_table);
	uint8_t *file_out_buf;
	int32_t err = 0;
	ALS_info("start\n");
	file_out_buf = kzalloc(FILE_SIZE, GFP_KERNEL);
	memset(file_out_buf, 0, FILE_SIZE);
	return 0;
}

int32_t stk6dax_update_registry(struct stk6dax_data *alps_data)
{
	uint32_t FILE_SIZE = sizeof(stk6dax_cali_table);
	uint8_t *file_buf;
	int32_t err = 0;
	ALS_info("start\n");
	file_buf = kzalloc(FILE_SIZE, GFP_KERNEL);
	memset(file_buf, 0, FILE_SIZE);
	memcpy(file_buf, &alps_data->cali_info.cali_para.als_version, FILE_SIZE);
	//err = STK6DAX_W_TO_STORAGE(alps_data, STK6DAX_CALI_FILE, file_buf, FILE_SIZE);

	if (err < 0)
	{
		kfree(file_buf);
		return -1;
	}

	ALS_info("Done\n");
	kfree(file_buf);
	return 0;
}

void stk6dax_get_reg_default_setting(uint8_t reg, uint16_t* value)
{
	uint16_t reg_count = 0, reg_num = sizeof(stk6dax_default_register_table) / sizeof(stk6dax_register_table);

	for (reg_count = 0; reg_count < reg_num; reg_count++)
	{
		if (stk6dax_default_register_table[reg_count].address == reg)
		{
			*value = (uint16_t)stk6dax_default_register_table[reg_count].value;
			return;
		}
	}

	*value = 0x7FFF;
}

static int32_t stk6dax_register_timer(struct stk6dax_data *alps_data, stk6dax_timer_type timer_type)
{
	ALS_info("regist 0x%X timer\n", timer_type);

	switch (timer_type)
	{
		case STK6DAX_DATA_TIMER_ALPS:
			strcpy(alps_data->alps_timer_info.wq_name, "stk_alps_wq");
			alps_data->alps_timer_info.timer_unit = M_SECOND;
			alps_data->alps_timer_info.interval_time = alps_data->als_info.als_it;
			alps_data->alps_timer_info.timer_cb = stk6dax_get_data_polling;
			alps_data->alps_timer_info.is_active = false;
			alps_data->alps_timer_info.is_exist = false;
			alps_data->alps_timer_info.any = alps_data;
			STK6DAX_TIMER_REGISTER(alps_data, &alps_data->alps_timer_info);
			break;
	}

	return 0;
}

void stk6dax_als_set_new_thd(struct stk6dax_data *alps_data, uint16_t alscode)
{
	uint16_t high_thd, low_thd;
	high_thd = alscode + STK6DAX_ALS_THRESHOLD;
	low_thd  = (alscode > STK6DAX_ALS_THRESHOLD) ? (alscode - STK6DAX_ALS_THRESHOLD) : 0;
	stk6dax_set_als_thd(alps_data, (uint16_t)high_thd, (uint16_t)low_thd);
}

void stk6dax_dump_reg(struct stk6dax_data *alps_data)
{
	uint8_t stk6dax_reg_map[] =
	{
        STK6DAX_REG_STATE,
        STK6DAX_REG_ALS01_DGAIN,
        STK6DAX_REG_ALS23_DGAIN,
        STK6DAX_REG_IT1,
        STK6DAX_REG_IT2,
        STK6DAX_REG_WAIT1,
        STK6DAX_REG_WAIT2,
        STK6DAX_REG_MODE_SET1,
        STK6DAX_REG_THDH1_ALS,
        STK6DAX_REG_THDH2_ALS,
        STK6DAX_REG_THDL1_ALS,
        STK6DAX_REG_THDL2_ALS,
        STK6DAX_REG_ALS_IT_EXT,
        STK6DAX_REG_FLAG,
        STK6DAX_REG_DATA1_ALS0,
        STK6DAX_REG_DATA2_ALS0,
        STK6DAX_REG_DATA1_ALS1,
        STK6DAX_REG_DATA2_ALS1,
        STK6DAX_REG_DATA1_ALS2,
        STK6DAX_REG_DATA2_ALS2,
        STK6DAX_REG_DATA1_ALS3,
        STK6DAX_REG_DATA2_ALS3,
        STK6DAX_REG_DATA_DG_FLAG,
        STK6DAX_REG_DATA_ALS23_DG,
        STK6DAX_REG_DATA_ALS01_DG,
        STK6DAX_REG_DATA_AGC_FLAG,
        STK6DAX_REG_DATA_AG_STATE,
        STK6DAX_REG_DATA_PD_REDUCE,
        STK6DAX_REG_DATA_ALS0_PD2IN1,
        STK6DAX_REG_PID,
        STK6DAX_REG_FIFO1,
        STK6DAX_REG_FIFO1_WM_LV,
        STK6DAX_REG_FIFO2_WM_LV,
        STK6DAX_REG_FIFO_INT,
        STK6DAX_REG_FIFO_FCNT1,
        STK6DAX_REG_FIFO_FCNT2,
        STK6DAX_REG_FIFO_OUT,
        STK6DAX_REG_FIFO_FLAG,
        STK6DAX_REG_FIFO_STA_SEL,
        STK6DAX_REG_AGC1,
        STK6DAX_REG_AGC2,
        STK6DAX_REG_AGC_SET1,
        STK6DAX_REG_AGC_SET2,
        STK6DAX_REG_SOFT_RESET,
        STK6DAX_REG_MODE_SET2,
        STK6DAX_REG_XFLAG,
        STK6DAX_REG_ALS_AGAIN
	};
	uint8_t i = 0;
	uint16_t n = sizeof(stk6dax_reg_map) / sizeof(stk6dax_reg_map[0]);
	int8_t reg_data;
	int ret = 0;

	for (i = 0; i < n; i++)
	{
		ret = STK6DAX_REG_READ(alps_data, stk6dax_reg_map[i], &reg_data);

		if (ret < 0)
		{
			ALS_err("fail, ret=%d\n", ret);
			return;
		}
		else
		{
			ALS_info("Reg[0x%2X] = 0x%2X\n", stk6dax_reg_map[i], (uint8_t)reg_data);
		}
	}
}

static int32_t stk6dax_check_pid(struct stk6dax_data *alps_data)
{
	uint8_t value;
	uint16_t i = 0, pid_num = (sizeof(stk6dax_pid_list) / sizeof(stk6dax_pid_list[0]));
	int err;
	err = STK6DAX_REG_READ(alps_data, STK6DAX_REG_PID, &value);

	if (err < 0)
	{
		ALS_err("fail, ret=%d\n", err);
		return err;
	}

	ALS_err("PID = 0x%x\n", value);
    alps_data->isTrimmed = 0;

	for (i = 0; i < pid_num; i++)
	{
		if (value == stk6dax_pid_list[i])
		{
            alps_data->isTrimmed = 1;
			return 0;
		}
	}

	return -1;
}

static int32_t stk6dax_get_otp_data(struct stk6dax_data *alps_data, uint8_t reg, uint8_t *data)
{
	int32_t ret = 0;

	do {
		ret = STK6DAX_REG_WRITE(alps_data, 0xFB, 0x01);
		if (ret < 0) break;
		ret = STK6DAX_REG_WRITE(alps_data, 0xF8, reg);
		if (ret < 0) break;
		ret = STK6DAX_REG_WRITE(alps_data, 0xFA, 0x02);
		if (ret < 0) break;

		STK6DAX_TIMER_BUSY_WAIT(alps_data, 1, 1, MS_DELAY); //delay 1ms

		ret = STK6DAX_REG_READ(alps_data, 0xF9, data);
		if (ret < 0) break;
		ret = STK6DAX_REG_WRITE(alps_data, 0xFB, 0x00);
		if (ret < 0) break;
	} while (0);

	if (ret < 0)
	{
		ALS_err("I2C Fail ret = %d\n", ret);
	}

	return ret;
}

static int32_t stk6dax_check_substrate(struct stk6dax_data *alps_data)
{
	int err = 0;
	uint8_t data[4];
	uint16_t data1819 = 0, data7677 = 0;

	do {
		err = stk6dax_get_otp_data(alps_data, 0x18, data);
		if (err < 0) break;
		err = stk6dax_get_otp_data(alps_data, 0x19, data + 1);
		if (err < 0) break;
		err = stk6dax_get_otp_data(alps_data, 0x76, data + 2);
		if (err < 0) break;
		err = stk6dax_get_otp_data(alps_data, 0x77, data + 3);
		if (err < 0) break;
	} while(0);

	if (err < 0)
	{
		ALS_err("Check substrate Error\n");
		return err;
	}

	data1819 = (data[0] << 8) | data[1];
	data7677 = (data[2] << 8) | data[3];

	if ((data1819 == 0) && (data7677 >= 3850) && (data7677 <= 6450))
	{
		ALS_info("is white substrate\n");
	}
	else
	{
		ALS_info("is black substrate\n");
	}
	return err;
}

static int32_t stk6dax_check_scaleData(struct stk6dax_data *alps_data)
{
	uint8_t value[2];
	int32_t scaleData = 0;
	int err;

	do {
		err = stk6dax_get_otp_data(alps_data, 0x18, value);
		if (err < 0) break;
		err = stk6dax_get_otp_data(alps_data, 0x19, value + 1);
		if (err < 0) break;
	} while(0);

	if (err < 0)
	{
		ALS_err("Check Scale Data Error");
		return err;
	}

	scaleData = (value[0] << 8) | value[1];

	ALS_info("scaleData %d\n", scaleData);
	if (scaleData)
	{
		if (scaleData > 0x8000)
		{
			scaleData = (-scaleData + 0x8000);
		}

		alps_data->als_info.scale_d = (uint32_t)(100000 - scaleData);
	}
	ALS_info("scale_d %d", alps_data->als_info.scale_d);
	return err;
}

static int32_t stk6dax_software_reset(struct stk6dax_data *alps_data)
{
	int32_t r;
	r = STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_SOFT_RESET, 0x0);

	if (r < 0)
	{
		ALS_err("software reset: read error after reset\n");
		return r;
	}

	STK6DAX_TIMER_BUSY_WAIT(alps_data, 13000, 15000, US_RANGE_DELAY);
	return 0;
}

int32_t stk6dax_fsm_restart(struct stk6dax_data *alps_data)
{
	int32_t r;
	r = STK6DAX_REG_READ_MODIFY_WRITE(alps_data,
									  STK6DAX_REG_STATE,
									  STK6DAX_STATE_EN_FSM_RESTART_MASK,
									  STK6DAX_STATE_EN_FSM_RESTART_MASK);
	if (r < 0)
	{
		ALS_err("fail\n");
		return r;
	}

	return 0;
}

/****************************************************************************************************
* ALS control API
****************************************************************************************************/
#ifdef STK_ALS_HAGC
uint16_t stk6dax_cal_curDGain(uint8_t gain_val)
{
    uint16_t ret_gain = 0;

    if (gain_val > STK6DAX_ALS_DGAIN64)
    {
        ret_gain = stk6dax_power(2, gain_val + 3);
    }
    else if (gain_val <= STK6DAX_ALS_DGAIN64)
    {
        ret_gain = stk6dax_power(4, gain_val);
    }

    return ret_gain;
}

uint8_t stk6dax_als_get_again_multiple(uint8_t gain)
{
    uint8_t value = 0;

    if (gain == STK6DAX_ALS_CI_2_0)
        value = STK6DAX_ALS_AGAIN_MULTI4;
    else if (gain == STK6DAX_ALS_CI_1_0)
        value = STK6DAX_ALS_AGAIN_MULTI2;
    else if (gain == STK6DAX_ALS_CI_0_5)
        value = STK6DAX_ALS_AGAIN_MULTI1;

    return value;
}

uint8_t stk6dax_als_get_pd_multiple(uint8_t gain, uint8_t pd_mode, uint8_t data_type)
{
    uint8_t value = 0;
    if (pd_mode == STK6DAX_ALS_AGC_PDMODE0)
    {
        if (data_type == STK6DAX_TYPE_ALS0)
        {
            if (gain == 0) value = 8;
            else if (gain == 1) value = 4;
            else if (gain == 2) value = 2;
            else if (gain == 3) value = 1;
        }
        else
        {
            if (gain == 0) value = 4;
            else if (gain == 1) value = 2;
            else if (gain == 2 || gain == 3) value = 1;
        }
    }
    else
    {
        ALS_err("Not support yet");
    }
    return value;
}

int32_t stk6dax_get_curGain(struct stk6dax_data *alps_data)
{
    int32_t ret = 0;
    uint8_t reg_value = 0;
    uint8_t pd_mode = 0;
    ret = STK6DAX_REG_READ(alps_data, 0xF6, &pd_mode);

    if (ret < 0)
    {
        return ret;
    }

    alps_data->als_info.als_cur_pd_mode = (pd_mode & STK6DAX_ALS_AGC_PDMODE_MASK) >> STK6DAX_ALS_AGC_PDMODE_SHIFT;
    // dgain
    ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_DATA_ALS01_DG, &reg_value);

    if (ret < 0)
    {
        return ret;
    }

    alps_data->als_info.als_cur_dgain[0] = stk6dax_cal_curDGain((reg_value & 0x07));
    alps_data->als_info.als_cur_dgain[1] = stk6dax_cal_curDGain((reg_value & 0x70) >> 4);
    ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_DATA_ALS23_DG, &reg_value);

    if (ret < 0)
    {
        return ret;
    }

    alps_data->als_info.als_cur_dgain[2] = stk6dax_cal_curDGain(reg_value & 0x07);
    alps_data->als_info.als_cur_dgain[3] = stk6dax_cal_curDGain((reg_value & 0x70) >> 4);
    // again
    ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_DATA_AG_STATE, &reg_value);

    if (ret < 0)
    {
        return ret;
    }

    alps_data->als_info.als_cur_again[0] = stk6dax_als_get_again_multiple(reg_value & 0x03);
    alps_data->als_info.als_cur_again[1] = stk6dax_als_get_again_multiple((reg_value & 0x0C) >> 2);
    alps_data->als_info.als_cur_again[2] = stk6dax_als_get_again_multiple((reg_value & 0x30) >> 4);
    alps_data->als_info.als_cur_again[3] = stk6dax_als_get_again_multiple((reg_value & 0xC0) >> 6);
    // PD
    ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_DATA_PD_REDUCE, &reg_value);

    if (ret < 0)
    {
        return ret;
    }

    alps_data->als_info.als_cur_pd_reduce[0] = stk6dax_als_get_pd_multiple(reg_value & STK6DAX_ALS0_AGC_PD_MASK, \
            alps_data->als_info.als_cur_pd_mode, \
            STK6DAX_TYPE_ALS0);
    alps_data->als_info.als_cur_pd_reduce[1] = stk6dax_als_get_pd_multiple((reg_value & STK6DAX_ALS1_AGC_PD_MASK) >> 2, \
            alps_data->als_info.als_cur_pd_mode, \
            STK6DAX_TYPE_ALS1);
    alps_data->als_info.als_cur_pd_reduce[2] = stk6dax_als_get_pd_multiple((reg_value & STK6DAX_ALS2_AGC_PD_MASK) >> 4, \
            alps_data->als_info.als_cur_pd_mode, \
            STK6DAX_TYPE_ALS2);
    alps_data->als_info.als_cur_pd_reduce[3] = stk6dax_als_get_pd_multiple((reg_value & STK6DAX_ALS3_AGC_PD_MASK) >> 6, \
            alps_data->als_info.als_cur_pd_mode, \
            STK6DAX_TYPE_ALS3);

    ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_DATA_ALS0_PD2IN1, &reg_value);
    ALS_info("ALS PD 2IN1 %x", reg_value);
    if (ret < 0)
    {
        return ret;
    }

    if (!(reg_value & STK6DAX_ALS0_AGC_PD2IN1_MASK))
    {
        alps_data->als_info.als_cur_pd_reduce[0] >>= 1;
    }

    ALS_info("Current DG Gain = ALS0:%d, ALS1:%d, ALS2:%d, ALS3:%d, AG Gain multiple = ALS0:%d, ALS1:%d, ALS2:%d, ALS3:%d",
            alps_data->als_info.als_cur_dgain[0],
            alps_data->als_info.als_cur_dgain[1],
            alps_data->als_info.als_cur_dgain[2],
            alps_data->als_info.als_cur_dgain[3],
            alps_data->als_info.als_cur_again[0],
            alps_data->als_info.als_cur_again[1],
            alps_data->als_info.als_cur_again[2],
            alps_data->als_info.als_cur_again[3]);
    ALS_info("Current PD Reduce multiple = ALS0:%d, ALS1:%d, ALS2:%d, ALS3:%d",
            alps_data->als_info.als_cur_pd_reduce[0],
            alps_data->als_info.als_cur_pd_reduce[1],
            alps_data->als_info.als_cur_pd_reduce[2],
            alps_data->als_info.als_cur_pd_reduce[3]);
    return 0;
}

void stk6dax_als_get_ratio(struct stk6dax_data *alps_data)
{
#ifdef STK_FIFO_ENABLE
    if (alps_data->als_info.als_cur_pd_mode == STK6DAX_ALS_AGC_PDMODE0)
    {
        alps_data->als_info.als_cur_ratio[0] = ((STK6DAX_ALS_DGAIN_MULTI1024 * STK6DAX_ALS_FIFO_AGAIN_MULTI32) / \
                                                (alps_data->als_info.als_cur_dgain[0] * \
                                                alps_data->als_info.als_cur_again[0]));

        alps_data->als_info.als_cur_ratio[1] = ((STK6DAX_ALS_DGAIN_MULTI1024 * STK6DAX_ALS_FIFO_AGAIN_MULTI16) / \
                                                (alps_data->als_info.als_cur_dgain[1] * \
                                                alps_data->als_info.als_cur_again[1]));

        alps_data->als_info.als_cur_ratio[2] = ((STK6DAX_ALS_DGAIN_MULTI1024 * STK6DAX_ALS_FIFO_AGAIN_MULTI16) / \
                                                (alps_data->als_info.als_cur_dgain[2] * \
                                                alps_data->als_info.als_cur_again[2]));
        alps_data->als_info.als_cur_ratio[3] = alps_data->als_info.als_cur_ratio[1];
    }
    else
    {
        ALS_err("Mode not supported");
    }
#else
    if (alps_data->als_info.als_cur_pd_mode == STK6DAX_ALS_AGC_PDMODE0)
    {
        alps_data->als_info.als_cur_ratio[0] = ((STK6DAX_ALS_DGAIN_MULTI1024 * STK6DAX_ALS_AGAIN_MULTI4 * 8) / \
                                                (alps_data->als_info.als_cur_dgain[0] * \
                                                alps_data->als_info.als_cur_again[0] * \
                                                alps_data->als_info.als_cur_pd_reduce[0]));

        alps_data->als_info.als_cur_ratio[1] = ((STK6DAX_ALS_DGAIN_MULTI1024 * STK6DAX_ALS_AGAIN_MULTI4 * 4) / \
                                                (alps_data->als_info.als_cur_dgain[1] * \
                                                alps_data->als_info.als_cur_again[1] * \
                                                alps_data->als_info.als_cur_pd_reduce[1]));

        alps_data->als_info.als_cur_ratio[2] = ((STK6DAX_ALS_DGAIN_MULTI1024 * STK6DAX_ALS_AGAIN_MULTI4 * 4) / \
                                                (alps_data->als_info.als_cur_dgain[2] * \
                                                alps_data->als_info.als_cur_again[2] * \
                                                alps_data->als_info.als_cur_pd_reduce[2]));
        alps_data->als_info.als_cur_ratio[3] = alps_data->als_info.als_cur_ratio[1];
    }
    else
    {
        ALS_err("Mode not supported");
    }
#endif

    // ALS_info("Current AGC ratio = ALS0:%d, ALS1:%d, ALS2:%d",
    //         alps_data->als_info.als_cur_ratio[0],
    //         alps_data->als_info.als_cur_ratio[1],
    //         alps_data->als_info.als_cur_ratio[2]);
}

#ifdef SEC_FFT_FLICKER_1024
uint8_t stk6dax_sec_dgain(uint8_t gain_val)
{
    uint8_t ret_gain = 0;
    if (gain_val > STK6DAX_ALS_DGAIN64)
    {
        ret_gain = gain_val + 3;
    }
    else if (gain_val <= STK6DAX_ALS_DGAIN64)
    {
        ret_gain = gain_val * 2;
    }
    return ret_gain;
}

uint8_t stk6dax_sec_again(uint8_t gain, uint8_t data_type)
{
    uint8_t value = 0;

    if (data_type == STK6DAX_TYPE_ALS0)
    {
        if (gain == STK6DAX_ALS_FIFO_AG_2)
            value = 5;
        else if (gain == STK6DAX_ALS_FIFO_AG_1)
            value = 4;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_5)
            value = 3;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_25)
            value = 2;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_125)
            value = 1;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_0625)
            value = 0;
    }
    else
    {
        if (gain == STK6DAX_ALS_FIFO_AG_2)
            value = 4;
        else if (gain == STK6DAX_ALS_FIFO_AG_1)
            value = 3;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_5)
            value = 2;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_25)
            value = 1;
        else if (gain == STK6DAX_ALS_FIFO_AG_0_125)
            value = 0;
    }

    return value;
}
#endif
#endif

static int32_t stk6dax_als_latency(stk6dax_data *alps_data)
{
    int32_t ret;
    uint8_t reg_value[2] = {0};
    uint32_t als_it_time = 0;
    uint8_t ext_it_reg = 0;

    ret = STK6DAX_REG_BLOCK_READ(alps_data, STK6DAX_REG_IT1, sizeof(reg_value), reg_value);

    if (ret < 0)
    {
        ALS_err("fail, ret=%d", ret);
    }

    ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_ALS_IT_EXT, &ext_it_reg);

    if (ret < 0)
    {
        return ret;
    }

    als_it_time = (((((reg_value[0] & 0x3f) << 8) | reg_value[1]) + 1) * 25) + ((ext_it_reg * 78125) + 5390000) / 100000; //convert time 130.8281 us
#ifdef STK_FIFO_ENABLE
    als_it_time *= STK_FIFO_I2C_READ_FRAME;
#endif

    als_it_time /= 1000;
    alps_data->als_info.als_it = als_it_time;

	if (als_info || alps_data->is_first)
		ALS_err("ALS IT = %d\n", alps_data->als_info.als_it);
	return 0;
}

static int32_t stk6dax_set_als_thd(stk6dax_data *alps_data, uint16_t thd_h, uint16_t thd_l)
{
	unsigned char val[4];
	int ret = 0;
	val[0] = (thd_h & 0xFF00) >> 8;
	val[1] = thd_h & 0x00FF;
	val[2] = (thd_l & 0xFF00) >> 8;
	val[3] = thd_l & 0x00FF;
	ret = STK6DAX_REG_WRITE_BLOCK(alps_data, STK6DAX_REG_THDH1_ALS, val, sizeof(val));

	if (ret < 0)
	{
		ALS_err("fail, ret=%d\n", ret);
	}

	return ret;
}

int32_t stk6dax_enable_als(stk6dax_data *alps_data, bool en)
{
	int32_t ret = 0;
	uint8_t reg_value = 0;

	if (alps_data->als_info.enable == en)
	{
		ALS_err("ALS already set\n");
		return ret;
	}

	ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_STATE, &reg_value);

	if (ret < 0)
	{
		return ret;
	}

	reg_value &= (~(STK6DAX_STATE_EN_WAIT_MASK | STK6DAX_STATE_EN_ALS_MASK));

	if (en)
	{
		reg_value |= STK6DAX_STATE_EN_ALS_MASK;
	}
	else
	{
#ifdef STK_ALS_CALI

		if (alps_data->als_info.cali_enable)
		{
			reg_value |= STK6DAX_STATE_EN_ALS_MASK;
		}

#endif
	}

	ret = STK6DAX_REG_READ_MODIFY_WRITE(alps_data,
										STK6DAX_REG_STATE,
										reg_value,
										0xFF);

	if (ret < 0)
	{
		return ret;
	}

	alps_data->als_info.enable = en;
	return ret;
}

int32_t stk6dax_als_get_data(stk6dax_data *alps_data, bool is_skip)
{
	uint8_t  raw_data[8];
	int      loop_count;
	int      err = 0;
	err = STK6DAX_REG_BLOCK_READ(alps_data, STK6DAX_REG_DATA1_ALS0, 8, &raw_data[0]);

	if (err < 0)
	{
		ALS_err("return err\n");
		return err;
	}

	if (is_skip)
		return err;

	for (loop_count = 0; loop_count < 4; loop_count++)
	{
		*(alps_data->als_info.last_raw_data + loop_count ) = (*(raw_data + (2 * loop_count)) << 8 | *(raw_data + (2 * loop_count + 1) ));
	}
	return err;
}

void stk6dax_get_data_polling(stk_timer_info *t_info)
{
	stk6dax_data *alps_data = (stk6dax_data*)t_info->any;
	uint32_t als_data[STK6DAX_TYPE_MAX];
#ifndef STK_FIFO_ENABLE
    uint8_t flag_value;
    uint8_t clk_status;
    int32_t ret = 0;
#endif

	if (!alps_data->als_info.enable)
	{
		return;
	}

#ifdef STK_FIFO_ENABLE
    if (alps_data->fifo_info.fifo_enable)
    {
		stk6dax_get_fifo_data_polling(alps_data);

		if (alps_data->is_local_avg_update && alps_data->fifo_info.fft_buf_idx != 0)
			stk_sec_report(alps_data);	//Stop reporting if it uses internal clk

#ifdef STK_FIFO_DATA_SW_SUMMATION
        if (alps_data->fifo_info.fifo_sum_cnt >= STK6DAX_ALS_SUMMATION_CNT)
        {
            alps_data->als_info.last_raw_data[0] = alps_data->fifo_info.fifo_sum_als0;
            alps_data->als_info.last_raw_data[1] = alps_data->fifo_info.fifo_sum_als1;
            alps_data->als_info.last_raw_data[2] = alps_data->fifo_info.fifo_sum_als2;
            alps_data->als_info.last_raw_data[3] = alps_data->fifo_info.fifo_sum_als3;
            alps_data->als_info.is_data_ready = true;
        }
#else
        //TODO: Check return value, if do not use sw summation.
        alps_data->als_info.last_raw_data[0] = alps_data->fifo_info.fifo_data0[0];
        alps_data->als_info.last_raw_data[1] = alps_data->fifo_info.fifo_data1[0];
        alps_data->als_info.last_raw_data[2] = alps_data->fifo_info.fifo_data2[0];
        alps_data->als_info.last_raw_data[3] = alps_data->fifo_info.fifo_data3[0];
        alps_data->als_info.is_data_ready = true;
#endif
    }
#else
#ifdef STK_CHK_CLK_SRC
    ret = STK6DAX_REG_READ(alps_data, 0x50, &clk_status);

    if (ret < 0)
    {
        ALS_err("i2c failed");
        return;
    }

    if (clk_status & 0x10)
    {
        ALS_err("External Clock");
    }
    else
    {
        ALS_err("Internal Clock");
    }

#endif
    // ALPS timer without FIFO control
    if (alps_data->als_info.enable)
    {
        ret = STK6DAX_REG_READ(alps_data, STK6DAX_REG_FLAG, &flag_value);

        if (ret < 0)
        {
            ALS_err("i2c failed");
            return;
        }

        if (flag_value & STK6DAX_FLG_ALS_DR_MASK)
        {
            stk6dax_als_get_data(alps_data, 0);
            stk6dax_get_curGain(alps_data);
            stk6dax_als_get_ratio(alps_data);
            //ALS0
            alps_data->als_info.last_raw_data[0] = alps_data->als_info.last_raw_data[0] * alps_data->als_info.als_cur_ratio[0];
            //ALS1
            alps_data->als_info.last_raw_data[1] = alps_data->als_info.last_raw_data[1] * alps_data->als_info.als_cur_ratio[1];
            //ALS2
            alps_data->als_info.last_raw_data[2] = alps_data->als_info.last_raw_data[2] * alps_data->als_info.als_cur_ratio[2];
            //ALS3
            alps_data->als_info.last_raw_data[3] = alps_data->als_info.last_raw_data[3] * alps_data->als_info.als_cur_ratio[3];
            alps_data->als_info.is_data_ready = true;
        }
        else
        {
            ALS_info("ALS data was not ready");
        }
    }
#endif
	if (alps_data->als_info.is_data_ready)
	{
		alps_data->als_info.is_data_ready = false;
		// Last information
		als_data[0] = (uint32_t)((alps_data->als_info.last_raw_data[0] * alps_data->als_info.scale) / 1000);
		als_data[1] = (uint32_t)((alps_data->als_info.last_raw_data[1] * alps_data->als_info.scale) / 1000);
		als_data[2] = (uint32_t)((alps_data->als_info.last_raw_data[2] * alps_data->als_info.scale) / 1000);
		als_data[3] = (uint32_t)((alps_data->als_info.last_raw_data[3] * alps_data->als_info.scale) / 1000);
		ALS_info("ALS0 Data = %llu, ALS1 data = %llu, ALS2 data = %llu, ALS3 data = %llu",
			alps_data->als_info.last_raw_data[0],
			alps_data->als_info.last_raw_data[1],
			alps_data->als_info.last_raw_data[2],
			alps_data->als_info.last_raw_data[3]);
		STK6DAX_ALS_REPORT(alps_data, als_data, STK6DAX_TYPE_MAX);
	}
}

#if IS_ENABLED(CONFIG_FLICKER_ANTI_ALIASING)
void stk6dax_switch_sample_rate(struct stk6dax_data *alps_data)
{
	if (!alps_data->als_info.enable)
	{
		APS_ERR("Sensor is not enable return");
		return;
	}
	if (als_info || alps_data->is_first)
		ALS_dbg("work here");

	stk6dax_enable_fifo(alps_data, false);
	STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_IT1, (sr_table[alps_data->cur_sample_rate].als_it >> 8) & STK6DAX_ALS_IT1_MASK);
	STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_IT2, sr_table[alps_data->cur_sample_rate].als_it & 0xFF);
	STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_ALS_IT_EXT, sr_table[alps_data->cur_sample_rate].als_it_ext);
	stk6dax_enable_fifo(alps_data, true);
	if (als_info || alps_data->is_first) {
		APS_ERR("Switch to short IT = %d\n", sr_table[alps_data->cur_sample_rate].als_it);
		APS_ERR("Switch to short ext IT = %d\n", sr_table[alps_data->cur_sample_rate].als_it_ext);
	}

	stk6dax_fsm_restart(alps_data);
	stk6dax_als_get_data(alps_data, 1);
	stk6dax_als_latency(alps_data);
	alps_data->alps_timer_info.interval_time = alps_data->als_info.als_it;
	alps_data->alps_timer_info.change_interval_time = true;
	// STK6D2X_TIMER_REGISTER(alps_data, &alps_data->alps_timer_info);
	// STK6D2X_TIMER_START(alps_data, &alps_data->alps_timer_info);
}
#endif

/****************************************************************************************************
* System Init. API
****************************************************************************************************/
static void stk6dax_init_para(struct stk6dax_data *alps_data,
							  struct stk6dax_platform_data *plat_data)
{
	memset(&alps_data->als_info, 0, sizeof(alps_data->als_info));
	alps_data->als_info.first_init  = true;
#ifdef STK_ALS_CALI

	if (alps_data->cali_info.cali_para.als_version != 0)
	{
		alps_data->als_info.scale = alps_data->cali_info.cali_para.als_scale;
	}
	else
#endif
	{
		alps_data->als_info.scale = plat_data->als_scale;
	}

	alps_data->pdata = plat_data;
	alps_data->als_info.is_data_ready = false;
	alps_data->index_last = 0;
	alps_data->is_first = true;
	alps_data->is_local_avg_update = false;
	alps_data->clear_local_average = 0;
	alps_data->uv_local_average    = 0;
	alps_data->ir_local_average    = 0;
	alps_data->is_clear_local_sat = false;
	alps_data->is_uv_local_sat    = false;
	alps_data->is_ir_local_sat    = false;

#if IS_ENABLED(CONFIG_SENSORS_FLICKER_SELF_TEST)
	alps_data->eol_enabled = false;
#endif

	stk6dax_check_scaleData(alps_data);
}

static int32_t stk6dax_init_all_reg(struct stk6dax_data *alps_data)
{
	int32_t ret = 0;
	uint16_t reg_count = 0, reg_num = sizeof(stk6dax_default_register_table) / sizeof(stk6dax_register_table);

	for (reg_count = 0; reg_count < reg_num; reg_count++)
	{
		ret = STK6DAX_REG_READ_MODIFY_WRITE(alps_data,
											stk6dax_default_register_table[reg_count].address,
											stk6dax_default_register_table[reg_count].value,
											stk6dax_default_register_table[reg_count].mask_bit);

		if (ret < 0)
		{
			ALS_err("write i2c error\n");
			return ret;
		}
	}

	return ret;
}

int32_t stk6dax_init_all_setting(stk6dax_data *alps_data)
{
	int32_t ret;
	ret = stk6dax_software_reset(alps_data);

	if (ret < 0)
		return ret;

	ret = stk6dax_check_pid(alps_data);

	if (ret < 0)
		return ret;

	ret = stk6dax_init_all_reg(alps_data);

	if (ret < 0)
		return ret;

	ret = stk6dax_check_substrate(alps_data);

	if (ret < 0)
		return ret;

#ifdef STK_FIFO_ENABLE
	stk6dax_fifo_init(alps_data);
#endif
	alps_data->first_init = true;
#if defined(CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS)
	alps_data->als_flag = false;
	alps_data->flicker_flag = false;
#endif
	stk6dax_dump_reg(alps_data);
	return 0;
}

void stk6dax_force_stop(stk6dax_data *alps_data)
{
	ALS_err("Stop ALPS timer\n");
	STK6DAX_TIMER_STOP(alps_data, &alps_data->alps_timer_info);

	ALS_err("FIFO disable\n");
	stk6dax_enable_fifo(alps_data, false);
	stk_power_ctrl(alps_data, false);
	if (alps_data->als_info.enable == true)
		alps_data->als_info.enable = false;
}

int32_t stk6dax_alps_set_config(stk6dax_data *alps_data, bool en)
{
	int32_t ret = 0;

	mutex_lock(&alps_data->config_lock);
	if (alps_data->first_init)
	{
		ret = stk6dax_request_registry(alps_data);

		if (ret < 0)
			goto err;

		stk6dax_init_para(alps_data, alps_data->pdata);
		stk6dax_get_curGain(alps_data);
		alps_data->first_init = false;
	}

	if (alps_data->als_info.enable == en)
	{
		ALS_err("ALS status is same (%d)\n", en);
		goto err;
	}

	if (en == 1)
		stk6dax_init_all_reg(alps_data);

	stk6dax_pin_control(alps_data, en);

	if (en)
	{
		ALS_err("ALPS Timer SETTING\n");

		if (!alps_data->alps_timer_info.is_exist)
		{
			stk6dax_als_latency(alps_data);
			ret = stk6dax_register_timer(alps_data, STK6DAX_DATA_TIMER_ALPS);
			if (ret < 0)
			{
				ALS_err("register timer fail\n");
				mutex_unlock(&alps_data->config_lock);
				return ret;
			}
		}
#if defined(CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS)
		if (alps_data->flicker_flag)
#endif
		{
			if (!alps_data->alps_timer_info.is_active)
			{
				ALS_err("STK6DAX_TIMER_START\n");
				ret = STK6DAX_TIMER_START(alps_data, &alps_data->alps_timer_info);
				if (ret < 0)
				{
					ALS_err(" start timer fail\n");
					mutex_unlock(&alps_data->config_lock);
					return ret;
				}
			}
		}
	}

#ifdef STK_ALS_ENABLE
	ret = stk6dax_enable_als(alps_data, en);
	if (ret < 0) {
		stk6dax_force_stop(alps_data);
		goto err;
	}
#endif

	if (!en &&  !alps_data->als_info.enable)
	{
		ALS_dbg("Stop ALPS timer\n");
        STK6DAX_TIMER_STOP(alps_data, &alps_data->alps_timer_info);
	}

#ifdef STK_FIFO_ENABLE

	if (alps_data->als_info.enable == true)
	{
		ALS_dbg("FIFO enable\n");
		stk6dax_enable_fifo(alps_data, true);
	}
	else
	{
		ALS_dbg("FIFO disable\n");
		stk6dax_enable_fifo(alps_data, false);
	}
#endif
	// stk6dax_dump_reg(alps_data);

err:
	mutex_unlock(&alps_data->config_lock);
	return 0;
}

#if defined(CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS)
void stk_als_init(struct stk6dax_data *alps_data)
{
	STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_IT1,
		(STK6DAX_ALS_IT25 >> 8) & STK6DAX_ALS_IT1_MASK);
	STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_IT2, STK6DAX_ALS_IT25 & 0xFF);
	STK6DAX_REG_WRITE(alps_data, STK6DAX_REG_ALS_IT_EXT, 0x0);
	stk6dax_enable_fifo(alps_data, false);
	stk6dax_fsm_restart(alps_data);
}

void stk_als_start(struct stk6dax_data *alps_data)
{
	ALS_dbg("stk_als_start\n");

	if (!alps_data->flicker_flag) {
		stk6dax_alps_set_config(alps_data, true);
		stk_als_init(alps_data);
	}
}

void stk_als_stop(struct stk6dax_data *alps_data)
{
	ALS_dbg("%s\n",__func__);

	if (!alps_data->flicker_flag)
		stk6dax_alps_set_config(alps_data, false);
}
#endif /* CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS */
