/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2021-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __INTERNAL__SEC_RELOC_GPIO_H__
#define __INTERNAL__SEC_RELOC_GPIO_H__

#include <linux/device.h>
#include <linux/samsung/builder_pattern.h>

struct reloc_gpio_chip {
	const char *label;
	size_t label_len;
	int base;
};

struct reloc_gpio_drvdata {
	struct builder bd;
	struct device *reloc_gpio_dev;
	struct reloc_gpio_chip *chip;
	size_t nr_chip;
	/* relocated gpio number which is request from
	 * check_requested_gpio.
	 */
	int check_gpio_num;
};

#endif /* */
