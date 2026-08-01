// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/slab.h>

#include <linux/samsung/debug/qcom/sec_qc_dbg_partition.h>
#include <linux/samsung/debug/qcom/sec_qc_user_reset.h>

#include "sec_qc_hw_param.h"

int __qc_extrc_info(struct qc_extra_info *extra_info,
		    struct qc_hw_param_buffer *buffer)
{
	char *extrc_buf;
	ssize_t sz_extrc_buf;
	size_t i;
	int err = 0;

	sz_extrc_buf = sec_qc_dbg_part_get_size(debug_index_reset_extrc_info);
	if (sz_extrc_buf <= 0) {
		err = -EINVAL;
		goto err_get_size;
	}

	extrc_buf = kmalloc(sz_extrc_buf, GFP_KERNEL);
	if (!extrc_buf)
		goto err_enomem;

	if (!sec_qc_dbg_part_read(debug_index_reset_extrc_info, extrc_buf)) {
		dev_warn(extra_info->dev, "failed to read debug paritition.\n");
		goto err_failed_to_read;
	}

	/* check " character and then change ' character */
	for (i = 0; i < SEC_DEBUG_RESET_EXTRC_SIZE; i++) {
		if (extrc_buf[i] == '"')
			extrc_buf[i] = '\'';
		if (extrc_buf[i] == '\0')
			break;
	}
	extrc_buf[SEC_DEBUG_RESET_EXTRC_SIZE - 1] = '\0';

	__qc_hw_param_printf(buffer, "\"LKL\":\"%s\"", extrc_buf);

err_failed_to_read:
	kfree(extrc_buf);
err_enomem:
err_get_size:
	return err;
}

static ssize_t extrc_info_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	struct qc_hw_param_drvdata *drvdata = dev_get_drvdata(dev);
	struct qc_extra_info *extra_info = &drvdata->extra_info;
	unsigned int reset_reason;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;
	int err;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	reset_reason = sec_qc_reset_reason_get();
	if (!__qc_hw_param_is_valid_reset_reason(reset_reason))
		goto err_invalid_reset_reason;

	__extra_info_report_reset_reason(reset_reason, buffer);

	err = __qc_extrc_info(extra_info, buffer);
	if (err != 0)
		dev_warn(dev, "extrc_info - error (%d)\n", err);

err_invalid_reset_reason:
	size = __qc_hw_param_strncpy(buffer, buf, SPECIAL_LEN_STR);
	__qc_hw_param_buffer_free(buffer);
	return size;
}
DEVICE_ATTR_RO(extrc_info);
