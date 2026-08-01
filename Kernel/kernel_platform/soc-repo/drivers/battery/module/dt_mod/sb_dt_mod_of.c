/*
 *  sb_dt_mod_of.c
 *  Samsung Mobile Battery DT Mod OF
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>

#include "sb_dt_mod_of.h"

struct property *create_of_property(char *name, void *value, int length)
{
	struct property *prop;

	prop = kzalloc(sizeof(*prop), GFP_KERNEL);
	if (!prop)
		return NULL;

	prop->name = name;
	prop->value = value;
	prop->length = length;
	return prop;
}
