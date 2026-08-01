/*
 *
 * $Id: stk6dax_sec.h
 *
 * Copyright (C) 2012~2018 Bk, sensortek Inc.
 *
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file COPYING in the main directory of this archive for
 * more details.
 *
 */

#ifndef __STK6DAX_SEC_H__
#define __STK6DAX_SEC_H__

#include <stk6dax.h>
#include <common_define.h>
#include <linux/version.h>

static bool power_gpio_en;
static int gpio_power;
static int probe_retry = 0;

// #define SUPPORT_SENSOR_CLASS

typedef struct stk6dax_wrapper
{
	struct i2c_manager      i2c_mgr;
	stk6dax_data            alps_data;
	struct device           *dev;
	struct device           *sensor_dev;
#ifdef SUPPORT_SENSOR_CLASS
	struct sensors_classdev als_cdev;
#endif
	struct input_dev        *als_input_dev;
	atomic_t                recv_reg;
} stk6dax_wrapper;

#endif // __STK6DAX_SEC_H__
