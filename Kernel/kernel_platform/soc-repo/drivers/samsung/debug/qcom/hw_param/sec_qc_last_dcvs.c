// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/sched/clock.h>

#include <linux/samsung/debug/qcom/sec_qc_dbg_partition.h>
#include <linux/samsung/debug/qcom/sec_qc_user_reset.h>

#include "sec_qc_hw_param.h"

static void __last_dcvs_report_reset_reason(unsigned int reset_reason,
					    struct qc_hw_param_buffer *buffer)
{
	const char *reset_reason_str;
	int reset_write_cnt;

	reset_reason_str = sec_qc_reset_reason_to_str(reset_reason);
	reset_write_cnt = sec_qc_get_reset_write_cnt();

	__qc_hw_param_printf(buffer, "\"RR\":\"%s\",", reset_reason_str);
	__qc_hw_param_printf(buffer, "\"RWC\":\"%d\",", reset_write_cnt);
}

static void __last_dcvs_report_apps(const dcvs_info_t *last_dcvs,
				    struct qc_hw_param_buffer *buffer)
{
	const apps_dcvs_t *apps = &last_dcvs->apps[0];
	const char *prefix[MAX_CLUSTER_NUM] = { "L3", "SC", "GC", "GP" };
	size_t i;

	for (i = 0; i < MAX_CLUSTER_NUM; i++)
		__qc_hw_param_printf(buffer, "\"%sKHz\":\"%u\",", prefix[i],
				     apps[i].cpu_KHz);
}

static void __last_dcvs_report_rpm(const dcvs_info_t *last_dcvs,
				   struct qc_hw_param_buffer *buffer)
{
	const rpm_dcvs_t *rpm = &last_dcvs->rpm;

	__qc_hw_param_printf(buffer, "\"DDRKHz\":\"%u\",", rpm->ddr_KHz);
}

static void __last_dcvs_report_batt(const dcvs_info_t *last_dcvs,
				    struct qc_hw_param_buffer *buffer)
{
	const batt_dcvs_t *batt = &last_dcvs->batt;

	__qc_hw_param_printf(buffer, "\"BCAP\":\"%d\",", batt->cap);
	__qc_hw_param_printf(buffer, "\"BVOL\":\"%d\",", batt->volt);
	__qc_hw_param_printf(buffer, "\"BTEM\":\"%d\",", batt->temp);
	__qc_hw_param_printf(buffer, "\"BCUR\":\"%d\",", batt->curr);
}

static void __last_dcvs_report_pon(const dcvs_info_t *last_dcvs,
				   struct qc_hw_param_buffer *buffer)
{
	const pon_dcvs_t *pon = &last_dcvs->pon;

	__qc_hw_param_printf(buffer, "\"PON\":\"%llx\",", pon->pon_reason);
	__qc_hw_param_printf(buffer, "\"PONF\":\"%llx\",", pon->fault_reason);
}

static ssize_t last_dcvs_show(struct device *dev, struct device_attribute *attr,
			      char *buf)
{
	unsigned int reset_reason;
	dcvs_info_t *last_dcvs;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	reset_reason = sec_qc_reset_reason_get();
	if (!__qc_hw_param_is_valid_reset_reason(reset_reason))
		goto err_invalid_reset_reason;

	last_dcvs = &qc_hw_param->ap_health->last_dcvs;

	__last_dcvs_report_reset_reason(reset_reason, buffer);
	__last_dcvs_report_apps(last_dcvs, buffer);
	__last_dcvs_report_rpm(last_dcvs, buffer);
	__last_dcvs_report_batt(last_dcvs, buffer);
	__last_dcvs_report_pon(last_dcvs, buffer);

	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

err_invalid_reset_reason:
	size = __qc_hw_param_strncpy(buffer, buf, DEFAULT_LEN_STR);
	__qc_hw_param_buffer_free(buffer);
	return size;
}
DEVICE_ATTR_RO(last_dcvs);
