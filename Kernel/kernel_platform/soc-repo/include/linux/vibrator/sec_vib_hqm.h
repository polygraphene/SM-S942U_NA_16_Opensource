// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2025 Samsung Electronics Co. Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */
#ifndef __SEC_VIB_HQM_H__
#define __SEC_VIB_HQM_H__

#define MAX_HW_PARAM_STR_LEN 1024
#define MAX_HW_PARAM_STRING 10
#define HWPARAM_DATA_LIMIT 100000

enum vib_hw_param {
	VIB_PROBE_FAIL,
	VIB_FIRMWARE_LOAD_ERROR,
	VIB_I2C_ERROR,
	VIB_HW_PARAM_MAX, // Last item, add new above
};
//update vib_param_print for new entry

struct sec_vib_hqm_drvdata {
	struct class *to_class;
	struct device *to_dev;
	bool is_registered;
	unsigned long long hw_param[VIB_HW_PARAM_MAX]; //bigdata
};

extern int sec_vib_hqm_register(struct sec_vib_hqm_drvdata *ddata);
extern int sec_vib_hqm_unregister(struct sec_vib_hqm_drvdata *ddata);
extern int inc_vib_hw_param(struct sec_vib_hqm_drvdata *ddata, enum vib_hw_param index);
#endif
