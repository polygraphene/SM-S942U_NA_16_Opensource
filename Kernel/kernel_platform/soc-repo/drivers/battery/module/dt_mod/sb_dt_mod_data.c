/*
 *  sb_dt_mod_data.c
 *  Samsung Mobile Battery DT Mod Data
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

struct data_header {
	int type;
	char *name;

	struct list_head list;
};

struct data_node {
	struct data_header header;

	struct list_head list;
};

struct data_property {
	struct data_header header;

	unsigned int op_type;
	void *value;
	unsigned int length;
};

static void INIT_DATA_HEADER(struct data_header *header, int type, char *name)
{
	header->type = type;
	header->name = name;
	INIT_LIST_HEAD(&header->list);
}

struct data_header *create_data_node(char *name)
{
	struct data_node *node = kzalloc(sizeof(struct data_node), GFP_KERNEL);

	if (!node)
		return NULL;

	INIT_DATA_HEADER(&node->header, DATA_TYPE_NODE, name);
	INIT_LIST_HEAD(&node->list);
	return &node->header;
}

struct data_header *create_data_property(char *name, int op_type, void *value, unsigned int length)
{
	struct data_property *property = kzalloc(sizeof(struct data_property), GFP_KERNEL);

	if (!property)
		return NULL;

	INIT_DATA_HEADER(&property->header, DATA_TYPE_PROPERTY, name);
	property->op_type = op_type;
	property->value = value;
	property->length = length;
	return &property->header;
}

int add_data_child(struct data_header *parent, struct data_header *child)
{
	struct data_node *node = container_of(parent, struct data_node, header);

	list_add_tail(&child->list, &node->list);
	return 0;
}

int get_data_type(struct data_header *header)
{
	return header->type;
}

char *get_data_name(struct data_header *header)
{
	return header->name;
}

struct data_header *first_child_header(struct data_header *parent)
{
	struct data_node *node = container_of(parent, struct data_node, header);

	return list_first_entry(&node->list, struct data_header, list);
}

struct data_header *next_child_header(struct data_header *child)
{
	return list_next_entry(child, list);
}

bool is_head_child(struct data_header *parent, struct data_header *child)
{
	struct data_node *node = container_of(parent, struct data_node, header);

	return list_entry_is_head(child, &node->list, list);
}

bool is_empty_child(struct data_header *parent)
{
	struct data_node *node = container_of(parent, struct data_node, header);

	return list_empty(&node->list);
}

unsigned int get_data_prop_op_type(struct data_header *prop_header)
{
	struct data_property *prop = container_of(prop_header, struct data_property, header);

	return prop->op_type;
}

void *get_data_prop_value(struct data_header *prop_header)
{
	struct data_property *prop = container_of(prop_header, struct data_property, header);

	return prop->value;
}

unsigned int get_data_prop_length(struct data_header *prop_header)
{
	struct data_property *prop = container_of(prop_header, struct data_property, header);

	return prop->length;
}

void free_data(struct data_header *header)
{
	// todo
}

int print_data(struct data_header *header, int depth, char *buf, int size, int max_size)
{
	static const char * const tab_str[] = { "", "\t", "\t\t", "\t\t\t", "\t\t\t\t", "\t\t\t\t\t" };
	static const char * const op_str[] = { "ADD", "REMOVE", "UPDATE", "UNKNOWN" };
	struct data_header *child;
	int ret = size;

	if (depth >= ARRAY_SIZE(tab_str))
		depth = ARRAY_SIZE(tab_str) - 1;

	for (child = first_child_header(header);
		!is_head_child(header, child);
		child = next_child_header(child)) {
		int type = get_data_type(child);
		char *name = get_data_name(child);

		if (type == DATA_TYPE_NODE) {
			ret += scnprintf(buf + ret, max_size - ret, "%s + Node: %s\n",
				tab_str[depth], name);
			ret += print_data(child, depth + 1, buf, ret, max_size);
		} else if (type == DATA_TYPE_PROPERTY) {
			unsigned int op_type = get_data_prop_op_type(child),
				length = get_data_prop_length(child);

			if (op_type >= ARRAY_SIZE(op_str) - 1)
				op_type = ARRAY_SIZE(op_str) - 1;

			ret += scnprintf(buf + ret, max_size - ret, "%s - Property: %s (Op: %s, Length: %d)\n",
				tab_str[depth], name, op_str[op_type], length);
		}
	}

	return ret;
}
