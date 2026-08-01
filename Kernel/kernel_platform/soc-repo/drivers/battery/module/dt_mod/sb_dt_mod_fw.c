/*
 *  sb_dt_mod_fw.c
 *  Samsung Mobile Battery DT Mod Firmware
 *
 *  Copyright (C) 2025 Samsung Electronics
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/firmware.h>

#include "sb_dt_mod_fw.h"
#include "sb_dt_mod_data.h"
#include "sb_dt_mod_log.h"

union fw_header {
	int raw_data;

	struct {
		unsigned type : 4,
			resv : 4,
			name_len : 8;
	} base;

	struct {
		unsigned type : 4,
			resv : 4,
			name_len : 8;
	} node;

	struct {
		unsigned type : 4,
			resv : 4,
			name_len : 8,
			length : 8,
			op : 8;
	} property;
};

struct data_header *load_data(const unsigned char *ptr, int *length)
{
	struct data_header *dt_header = NULL;
	union fw_header header = { 0, };
	unsigned char *value = NULL;
	int now_len = 0;
	char *name;

	header.raw_data = *(int *)ptr;
	now_len += sizeof(union fw_header);
	dt_dbg("header = 0x%x, len = %d\n", header.raw_data, now_len);

	if (header.base.type == DATA_TYPE_BREAK)
		goto end_load_data;

	if (header.base.name_len <= 0)
		goto err_alloc_name;

	name = kzalloc(header.base.name_len, GFP_KERNEL);
	if (!name)
		goto err_alloc_name;

	memcpy(name, ptr + now_len, header.base.name_len);
	now_len += header.base.name_len;

	if (header.base.type == DATA_TYPE_NODE) {
		dt_header = create_data_node(name);
		if (!dt_header)
			goto err_create_node;

		dt_dbg("node - name = 0x%s, len = %d\n", name, now_len);
		*length = now_len;
		return dt_header;
	}

	if (header.base.type == DATA_TYPE_PROPERTY) {
		if (header.property.length > 0) {
			value = kzalloc(header.property.length, GFP_KERNEL);
			if (!value)
				goto err_alloc_value;

			memcpy(value, ptr + now_len, header.property.length);
		}
		now_len += header.property.length;

		dt_header = create_data_property(name, header.property.op, value, header.property.length);
		if (!dt_header)
			goto err_create_prop;

		dt_dbg("property - name = 0x%s, len = %d\n", name, now_len);
		*length = now_len;
		return dt_header;
	}

err_create_prop:
	kfree(value);
err_create_node:
err_alloc_value:
	kfree(name);
err_alloc_name:
end_load_data:
	*length = now_len;
	return NULL;
}

static int load_dt_fw_data(struct data_header *parent,
	const unsigned char *ptr, const unsigned char *end)
{
	int ret = 0;

	while (ptr + ret < end) {
		struct data_header *child;
		int read_length = 0;

		child = load_data(ptr + ret, &read_length);
		ret += read_length;
		dt_dbg("dt ret = %d\n", ret);

		if (child == NULL)
			return ret;

		add_data_child(parent, child);

		if (get_data_type(child) == DATA_TYPE_NODE) {
			read_length = load_dt_fw_data(child, ptr + ret, end);
			ret += read_length;
			dt_dbg("dt ret = %d\n", ret);
		}
	}

	return ret;
}

struct data_header *load_dt_fw(const char *path)
{
	const struct firmware *fw = NULL;
	struct data_header *root = NULL;
	int ret = 0;

	ret = request_firmware_direct(&fw, path, NULL);
	if (ret < 0)
		goto err_req_fw;

	if ((!fw->data) || (fw->size <= 0)) {
		ret = -EINVAL;
		goto err_invalid_fw;
	}

	root = create_data_node(ROOT_NODE_NAME);
	if (!root) {
		ret = -ENOMEM;
		goto err_alloc_root;
	}

	ret = load_dt_fw_data(root, fw->data, fw->data + fw->size);
	ret = (ret == fw->size) ? 0 : (ret * (-1));
	release_firmware(fw);

	if (ret < 0)
		goto err_data;

	return root;

err_alloc_root:
err_invalid_fw:
	release_firmware(fw);
err_req_fw:
err_data:
	free_data(root);
	return ERR_PTR(ret);
}
