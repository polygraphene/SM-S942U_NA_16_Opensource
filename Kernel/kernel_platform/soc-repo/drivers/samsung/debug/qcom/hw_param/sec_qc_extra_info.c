// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/ctype.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/slab.h>

#include <linux/samsung/debug/qcom/sec_qc_rbcmd.h>
#include <linux/samsung/debug/qcom/sec_qc_dbg_partition.h>
#include <linux/samsung/debug/qcom/sec_qc_user_reset.h>

#include "sec_qc_hw_param.h"

static void __extra_info_report_task(const _kern_ex_info_t *kinfo,
				     struct qc_hw_param_buffer *buffer)
{
	unsigned long long rem_nsec;
	unsigned long long ts_nsec;

	ts_nsec = kinfo->ktime;
	rem_nsec = do_div(ts_nsec, 1000000000ULL);

	__qc_hw_param_printf(buffer, "\"KTIME\":\"%llu.%06llu\",", ts_nsec,
			     rem_nsec / 1000ULL);
	__qc_hw_param_printf(buffer, "\"CPU\":\"%d\",", kinfo->cpu);
	__qc_hw_param_printf(buffer, "\"TASK\":\"%s\",", kinfo->task_name);
}

static void __extra_info_report_smmu(const _kern_ex_info_t *kinfo,
				     struct qc_hw_param_buffer *buffer)
{
	const ex_info_smmu_t *smmu = &kinfo->smmu;

	if (!smmu->fsr)
		return;

	__qc_hw_param_printf(buffer, "\"SDN\":\"%s\",", smmu->dev_name);
	__qc_hw_param_printf(buffer, "\"FSR\":\"%x\",", smmu->fsr);

	if (!smmu->fsynr0)
		return;

	__qc_hw_param_printf(buffer, "\"FSY0\":\"%x\",", smmu->fsynr0);
	__qc_hw_param_printf(buffer, "\"FSY1\":\"%x\",", smmu->fsynr1);
	__qc_hw_param_printf(buffer, "\"IOVA\":\"%08lx\",", smmu->iova);
	__qc_hw_param_printf(buffer, "\"FAR\":\"%016lx\",", smmu->far);
	__qc_hw_param_printf(buffer, "\"SMN\":\"%s\",", smmu->mas_name);
	__qc_hw_param_printf(buffer, "\"CB\":\"%d\",", smmu->cbndx);
	__qc_hw_param_printf(buffer, "\"SOFT\":\"%016llx\",", smmu->phys_soft);
	__qc_hw_param_printf(buffer, "\"ATOS\":\"%016llx\",", smmu->phys_atos);
	__qc_hw_param_printf(buffer, "\"SID\":\"%x\",", smmu->sid);
}

static void __extra_info_report_badmode(const _kern_ex_info_t *kinfo,
					struct qc_hw_param_buffer *buffer)
{
	const ex_info_badmode_t *badmode = &kinfo->badmode;

	if (!badmode->esr)
		return;

	__qc_hw_param_printf(buffer, "\"BDR\":\"%08x\",", badmode->reason);
	__qc_hw_param_printf(buffer, "\"BDRS\":\"%s\",", badmode->handler_str);
	__qc_hw_param_printf(buffer, "\"BDE\":\"%08x\",", badmode->esr);
	__qc_hw_param_printf(buffer, "\"BDES\":\"%s\",", badmode->esr_str);
}

static void __extra_info_report_fault(const _kern_ex_info_t *kinfo,
				      struct qc_hw_param_buffer *buffer)
{
	const ex_info_fault_t *fault = &kinfo->fault[0];
	int cpu = kinfo->cpu;

	if ((cpu < 0) || (cpu > num_present_cpus()))
		return;

	if (fault[cpu].esr) {
		__qc_hw_param_printf(buffer, "\"ESR\":\"%08x\",",
				     fault[cpu].esr);
		__qc_hw_param_printf(buffer, "\"FNM\":\"%s\",", fault[cpu].str);
		__qc_hw_param_printf(buffer, "\"FV1\":\"%016llx\",",
				     fault[cpu].var1);
		__qc_hw_param_printf(buffer, "\"FV2\":\"%016llx\",",
				     fault[cpu].var2);
	}

	__qc_hw_param_printf(buffer, "\"FAULT\":\"pgd=%016llx VA=%016llx ",
			     fault[cpu].pte[0], fault[cpu].pte[1]);
	__qc_hw_param_printf(buffer, "*pgd=%016llx *pud=%016llx ",
			     fault[cpu].pte[2], fault[cpu].pte[3]);
	__qc_hw_param_printf(buffer, "*pmd=%016llx *pte=%016llx\",",
			     fault[cpu].pte[4], fault[cpu].pte[5]);
}

static void __extra_info_report_dying_msg(const rst_exinfo_t *rst_exinfo,
					  struct qc_hw_param_buffer *buffer)
{
	const _kern_ex_info_t *kinfo = &rst_exinfo->kern_ex_info.info;

	__qc_hw_param_printf(buffer, "\"BUG\":\"%s\",", kinfo->bug_buf);
	if (strlen(kinfo->panic_buf))
		__qc_hw_param_printf(buffer, "\"PANIC\":\"%s\",",
				     kinfo->panic_buf);
	else if (rst_exinfo->uc_ex_info.magic == RESTART_REASON_SEC_DEBUG_MODE)
		__qc_hw_param_printf(buffer, "\"PANIC\":\"UCS-%s\",",
				     rst_exinfo->uc_ex_info.str);
}

static void __extra_info_report_context(const _kern_ex_info_t *kinfo,
					struct qc_hw_param_buffer *buffer)
{
	__qc_hw_param_printf(buffer, "\"PC\":\"%s\",", kinfo->pc);
	__qc_hw_param_printf(buffer, "\"LR\":\"%s\",", kinfo->lr);
	__qc_hw_param_printf(buffer, "\"UFS\":\"%s\",", kinfo->ufs_err);
	__qc_hw_param_printf(buffer, "\"ROT\":\"W%dC%d\",",
			     __qc_hw_param_read_param0("wb"),
			     __qc_hw_param_read_param0("ddi"));
	__qc_hw_param_printf(buffer, "\"STACK\":\"%s\"", kinfo->backtrace);
}

static inline bool __extra_info_kinfo_is_valid(const _kern_ex_info_t *kinfo)
{
	size_t i;

	for (i = 0; i < sizeof(kinfo->bug_buf); i++) {
		if (kinfo->bug_buf[i] == '\0')
			break;
		else if (!isascii(kinfo->bug_buf[i]) ||
			 !isprint(kinfo->bug_buf[i]))
			return false;
	}

	for (i = 0; i < sizeof(kinfo->panic_buf); i++) {
		if (kinfo->panic_buf[i] == '\0')
			break;
		else if (!isascii(kinfo->panic_buf[i]) ||
			 !isprint(kinfo->panic_buf[i]))
			return false;
	}

	return true;
}

int __qc_extra_info(struct qc_extra_info *extra_info,
		    struct qc_hw_param_buffer *buffer)
{
	rst_exinfo_t *rst_exinfo;
	_kern_ex_info_t *kinfo;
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

	kinfo = &rst_exinfo->kern_ex_info.info;
	/* FIXME: it seems like, if the 1st upload is not a kernel panic,
	 * 'kinfo' area is not initialized by BL.
	 */
	if (!__extra_info_kinfo_is_valid(kinfo))
		memset(kinfo, 0x0, sizeof(*kinfo));

	__extra_info_report_task(kinfo, buffer);
	__extra_info_report_smmu(kinfo, buffer);
	__extra_info_report_badmode(kinfo, buffer);
	__extra_info_report_fault(kinfo, buffer);
	__extra_info_report_dying_msg(rst_exinfo, buffer);
	__extra_info_report_context(kinfo, buffer);

err_failed_to_read:
	kfree(rst_exinfo);
err_enomem:
	return err;
}

static ssize_t extra_info_show(struct device *dev,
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

	err = __qc_extra_info(extra_info, buffer);
	if (err != 0)
		dev_warn(dev, "extra_info - error (%d)\n", err);

err_invalid_reset_reason:
	size = __qc_hw_param_strncpy(buffer, buf, EXTRA_LEN_STR);
	__qc_hw_param_buffer_free(buffer);
	return size;
}
DEVICE_ATTR_RO(extra_info);
