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

int __qc_extrm_info(struct qc_extra_info *extra_info,
		    struct qc_hw_param_buffer *buffer)
{
	char *extrm_buf;
	ssize_t sz_extrm_buf;
	int err = 0;

	sz_extrm_buf = sec_qc_dbg_part_get_size(debug_index_reset_rkplog);
	if (sz_extrm_buf <= 0) {
		err = -EINVAL;
		goto err_get_size;
	}

	extrm_buf = kmalloc(sz_extrm_buf, GFP_KERNEL);
	if (!extrm_buf) {
		err = -ENOMEM;
		goto err_enomem;
	}

	if (!sec_qc_dbg_part_read(debug_index_reset_rkplog, extrm_buf)) {
		dev_warn(extra_info->dev, "failed to read debug paritition.\n");
		err = -EACCES;
		goto err_failed_to_read;
	}

	extrm_buf[SEC_DEBUG_RESET_ETRM_SIZE - 1] = '\0';

	__qc_hw_param_printf(buffer, "\"CPUCP\":\"%s\"", extrm_buf);

err_failed_to_read:
	kfree(extrm_buf);
err_enomem:
err_get_size:
	return err;
}

static ssize_t extrm_info_show(struct device *dev,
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

	err = __qc_extrm_info(extra_info, buffer);
	if (err != 0)
		dev_warn(dev, "extrm_info - error (%d)\n", err);

err_invalid_reset_reason:
	size = __qc_hw_param_strncpy(buffer, buf, SPECIAL_LEN_STR);
	__qc_hw_param_buffer_free(buffer);
	return size;
}
DEVICE_ATTR_RO(extrm_info);
