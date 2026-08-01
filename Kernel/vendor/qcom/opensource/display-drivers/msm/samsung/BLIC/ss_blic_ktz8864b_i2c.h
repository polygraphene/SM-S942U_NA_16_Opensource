/*
 * ktz8864b_hw_i2c.h - Platform data for ktz8864b backlight driver
 *
 * Copyright (C) 2024 Samsung Electronics
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 */
#include "../ss_dsi_panel_common.h"

enum {
	BLIC_ADDR = 0,
	BLIC_VAL,
	BLIC_MAX,
};

int ss_blic_ktz8864b_init(void);
int ss_blic_ktz8864b_control(u8 (*data)[BLIC_MAX], int size);

struct ss_blic_ktz8864b_info {
	struct i2c_client *client;
};
