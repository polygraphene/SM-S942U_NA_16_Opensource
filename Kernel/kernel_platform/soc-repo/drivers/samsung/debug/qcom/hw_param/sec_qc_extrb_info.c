// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/module.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/slab.h>

#include <linux/samsung/debug/qcom/sec_qc_dbg_partition.h>
#include <linux/samsung/debug/qcom/sec_qc_user_reset.h>

#include "sec_qc_hw_param.h"

static void __extrb_info_report_rpm_ex_info(const rst_exinfo_t *rst_exinfo,
					    struct qc_hw_param_buffer *buffer)
{
	const rpm_exinfo_t *rpm_ex_info = &rst_exinfo->rpm_ex_info;
	int idx, cnt, max_cnt;

	if (rpm_ex_info->info.magic != RPM_EX_INFO_MAGIC ||
	    rpm_ex_info->info.nlog <= 0)
		return;

	__qc_hw_param_printf(buffer, "\"RPM\":\"");

	if (rpm_ex_info->info.nlog > 5) {
		idx = rpm_ex_info->info.nlog % 5;
		max_cnt = 5;
	} else {
		idx = 0;
		max_cnt = rpm_ex_info->info.nlog;
	}

	for (cnt = 0; cnt < max_cnt; cnt++, idx++) {
		const __rpm_log_t *rpm_log = &rpm_ex_info->info.log[idx % 5];
		unsigned long ts_nsec = (unsigned long)rpm_log->nsec;
		unsigned long rem_nsec = do_div(ts_nsec, 1000000000);

		__qc_hw_param_printf(buffer, "%lu.%06lu ", ts_nsec,
				     rem_nsec / 1000);
		__qc_hw_param_printf(buffer, "%s ", rpm_log->msg);
		__qc_hw_param_printf(buffer, "%x %x %x %x", rpm_log->arg[0],
				     rpm_log->arg[1], rpm_log->arg[2],
				     rpm_log->arg[3]);

		__qc_hw_param_printf(buffer, "%s",
				     (cnt == max_cnt - 1) ? "\"," : "/");
	}
}

static void __extrb_info_report_tz_ex_info(const rst_exinfo_t *rst_exinfo,
					   struct qc_hw_param_buffer *buffer)
{
	const tz_exinfo_t *tz_ex_info = &rst_exinfo->tz_ex_info;
	const char *tz_cpu_status[6] = { "NA", "R", "PC", "WB", "IW", "IWT" };
	int cnt, max_cnt;

	__qc_hw_param_printf(buffer, "\"TZ_RR\":\"%s\"", tz_ex_info->msg);
	__qc_hw_param_printf(buffer, ",\"TZBC\":\"");

	max_cnt = sizeof(tz_ex_info->cpu_status);
	max_cnt = max_cnt / sizeof(tz_ex_info->cpu_status[0]);

	for (cnt = 0; cnt < max_cnt; cnt++) {
		if (tz_ex_info->cpu_status[cnt] >
		    INVALID_WARM_TERM_ENTRY_EXIT_COUNT)
			__qc_hw_param_printf(buffer, "%s", tz_cpu_status[0]);
		else
			__qc_hw_param_printf(
				buffer, "%s",
				tz_cpu_status[tz_ex_info->cpu_status[cnt]]);

		if (cnt != max_cnt - 1)
			__qc_hw_param_printf(buffer, ",");
	}
	__qc_hw_param_printf(buffer, "\"");
}

static void __extrb_info_report_pimem_ex_info(const rst_exinfo_t *rst_exinfo,
					      struct qc_hw_param_buffer *buffer)
{
	const pimem_exinfo_t *pimem_info = &rst_exinfo->pimem_info;

	__qc_hw_param_printf(buffer,
			     ",\"PIMEM\":\"0x%08x,0x%08x,0x%08x,0x%08x\"",
			     pimem_info->esr, pimem_info->ear0,
			     pimem_info->esr_sdi, pimem_info->ear0_sdi);
}

static void
__extrb_info_report_cpu_stuck_ex_info(const rst_exinfo_t *rst_exinfo,
				      struct qc_hw_param_buffer *buffer)
{
	const cpu_stuck_exinfo_t *cpu_stuck_info = &rst_exinfo->cpu_stuck_info;

	__qc_hw_param_printf(
		buffer, ",\"COST\":\"%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld\"",
		cpu_stuck_info->cpu[0], cpu_stuck_info->cpu[1],
		cpu_stuck_info->cpu[2], cpu_stuck_info->cpu[3],
		cpu_stuck_info->cpu[4], cpu_stuck_info->cpu[5],
		cpu_stuck_info->cpu[6], cpu_stuck_info->cpu[7]);
}

static void
__extrb_info_report_cpu_hyp_ex_info(const rst_exinfo_t *rst_exinfo,
				    struct qc_hw_param_buffer *buffer)
{
	const hyp_exinfo_t *hyp_ex_info = &rst_exinfo->hyp_ex_info;

	__qc_hw_param_printf(buffer, ",\"HYC\":\"%d\"",
			     hyp_ex_info->s2_fault_counter);
	__qc_hw_param_printf(buffer, ",\"HYP\":\"%s\"", hyp_ex_info->msg);
}

static void
__extrb_info_report_cpu_kern_ex_info(const rst_exinfo_t *rst_exinfo,
				     struct qc_hw_param_buffer *buffer)
{
	const _kern_ex_info_t *kern_ex_info = &rst_exinfo->kern_ex_info.info;
	int idx, max_cnt;

	__qc_hw_param_printf(buffer, ",\"LPM\":\"");
	max_cnt = sizeof(kern_ex_info->lpm_state);
	max_cnt = max_cnt / sizeof(kern_ex_info->lpm_state[0]);
	for (idx = 0; idx < max_cnt; idx++) {
		__qc_hw_param_printf(buffer, "%x",
				     kern_ex_info->lpm_state[idx]);
		if (idx != max_cnt - 1)
			__qc_hw_param_printf(buffer, ",");
	}

	__qc_hw_param_printf(buffer, "\"");
	__qc_hw_param_printf(buffer, ",\"PKO\":\"%x\"", kern_ex_info->pko);
}

static char *ddr_info __ro_after_init;

module_param_named(dram_info, ddr_info, charp, 0440);

static void __extrb_info_report_ddrid_ex_info(const rst_exinfo_t *rst_exinfo,
					      struct qc_hw_param_buffer *buffer)
{
	if (!ddr_info) {
		__qc_hw_param_printf(buffer, ",\"DDRID\":\"unknown\"");
		return;
	}

	__qc_hw_param_printf(buffer, ",\"DDRID\":\"%.*s,%.*s,%.*s,%s\"", 2,
			     ddr_info, 2, ddr_info + 2, 2, ddr_info + 4,
			     ddr_info + 6);
}

int __qc_extrb_info(struct qc_extra_info *extra_info,
		    struct qc_hw_param_buffer *buffer)
{
	rst_exinfo_t *rst_exinfo;
	int err = 0;

	rst_exinfo = kmalloc(sizeof(rst_exinfo_t), GFP_KERNEL);
	if (!rst_exinfo) {
		err = -ENOMEM;
		goto err_enomem;
	}

	if (!sec_qc_dbg_part_read(debug_index_reset_ex_info, rst_exinfo)) {
		dev_warn(extra_info->dev, "failed to read debug paritition.\n");
		err = -EACCES;
		goto err_failed_to_read;
	}

	__extrb_info_report_rpm_ex_info(rst_exinfo, buffer);
	__extrb_info_report_tz_ex_info(rst_exinfo, buffer);
	__extrb_info_report_pimem_ex_info(rst_exinfo, buffer);
	__extrb_info_report_cpu_stuck_ex_info(rst_exinfo, buffer);
	__extrb_info_report_cpu_hyp_ex_info(rst_exinfo, buffer);
	__extrb_info_report_cpu_kern_ex_info(rst_exinfo, buffer);
	__extrb_info_report_ddrid_ex_info(rst_exinfo, buffer);

err_failed_to_read:
	kfree(rst_exinfo);
err_enomem:
	return err;
}

static ssize_t extrb_info_show(struct device *dev,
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

	err = __qc_extrb_info(extra_info, buffer);
	if (err != 0)
		dev_warn(dev, "extrb_info - error (%d)\n", err);

err_invalid_reset_reason:
	size = __qc_hw_param_strncpy(buffer, buf, SPECIAL_LEN_STR);
	__qc_hw_param_buffer_free(buffer);
	return size;
}
DEVICE_ATTR_RO(extrb_info);
