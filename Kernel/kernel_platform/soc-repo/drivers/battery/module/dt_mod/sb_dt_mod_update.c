/*
 *  sb_dt_mod_update.c
 *  Samsung Mobile Battery DT Mod Update
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>

#include "sb_dt_mod_data.h"
#include "sb_dt_mod_of.h"
#include "sb_dt_mod_update.h"

static int update_dt_property(struct device_node *np, struct data_header *header)
{
	struct property *old_prop = NULL, *new_prop = NULL;
	int ret = 0, op_type;

	old_prop = find_of_property(np, get_data_name(header));
	op_type = get_data_prop_op_type(header);

	if (old_prop) {
		ret = remove_of_property(np, old_prop);
		if (ret)
			return ret;
	}

	switch (op_type) {
	case DATA_PROP_OP_TYPE_ADD:
	case DATA_PROP_OP_TYPE_UPDATE:
		new_prop = create_of_property(get_data_name(header),
			get_data_prop_value(header), get_data_prop_length(header));
		if (!new_prop) {
			ret = -ENOMEM;
			goto err_create_prop;
		}

		ret = update_of_property(np, new_prop);
		break;
	case DATA_PROP_OP_TYPE_REMOVE:
	default:
		break;
	}

	return 0;

err_create_prop:
	if (old_prop)
		add_of_property(np, old_prop);

	return ret;
}

static int update_dt_node(struct device_node *parent, struct data_header *header)
{
	struct device_node *np = NULL;
	struct data_header *child;
	int ret = 0;

	np = find_of_node_by_name(parent, get_data_name(header));
	if (!np)
		return -ENODEV;

	if (is_empty_child(header))
		return 0;

	for (child = first_child_header(header);
		!is_head_child(header, child);
		child = next_child_header(child)) {
		int type = DATA_TYPE_NONE;

		type = get_data_type(child);
		if (type == DATA_TYPE_NODE)
			ret += update_dt_node(np, child);
		else if (type == DATA_TYPE_PROPERTY)
			ret += (update_dt_property(np, child) == 0) ?
				1 : 0;
	}

	return ret;
}

int update_dt_data(struct data_header *root)
{
	struct data_header *child;
	int ret = 0;

	for (child = first_child_header(root);
		!is_head_child(root, child);
		child = next_child_header(child)) {

		ret += update_dt_node(NULL, child);
	}

	return ret;
}
