/*
 * sb_dt_mod_data.h
 * Samsung Mobile Battery DT Mod Data Header
 *
 * Copyright (C) 2025 Samsung Electronics, Inc.
 *
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef __SB_DT_MOD_DATA_H
#define __SB_DT_MOD_DATA_H __FILE__

#include <linux/list.h>

#define ROOT_NODE_NAME		"root"

#define DATA_TYPE_NONE		0
#define DATA_TYPE_NODE		1
#define DATA_TYPE_PROPERTY	2
#define DATA_TYPE_BREAK		3

#define DATA_PROP_OP_TYPE_ADD		0
#define DATA_PROP_OP_TYPE_REMOVE	1
#define DATA_PROP_OP_TYPE_UPDATE	2

struct data_header;
struct data_header *create_data_node(char *name);
struct data_header *create_data_property(char *name, int op_type, void *value, unsigned int length);
int add_data_child(struct data_header *parent, struct data_header *child);

int get_data_type(struct data_header *header);
char *get_data_name(struct data_header *header);

struct data_header *first_child_header(struct data_header *parent);
struct data_header *next_child_header(struct data_header *child);
bool is_head_child(struct data_header *parent, struct data_header *child);
bool is_empty_child(struct data_header *parent);

unsigned int get_data_prop_op_type(struct data_header *prop_header);
void *get_data_prop_value(struct data_header *prop_header);
unsigned int get_data_prop_length(struct data_header *prop_header);

void free_data(struct data_header *header);

int print_data(struct data_header *header, int depth, char *buf, int size, int max_size);

#endif /* __SB_DT_MOD_DATA_H */
