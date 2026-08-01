/*
 * max77816_i2c.h - Platform data for max77816 buck booster hw i2c driver
 *
 * Copyright (C) 2021 Samsung Electronics
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 */
#include "../ss_dsi_panel_common.h"

enum {
	BOOSTIC_ADDR = 0,
	BOOSTIC_VAL,
	BOOSTIC_MAX,
};

int ss_boost_max77816_init(void);
int ss_boost_max77816_control(u8 (*data)[BOOSTIC_MAX], int size);

struct ss_boost_max77816_info {
	struct i2c_client *client;
};
