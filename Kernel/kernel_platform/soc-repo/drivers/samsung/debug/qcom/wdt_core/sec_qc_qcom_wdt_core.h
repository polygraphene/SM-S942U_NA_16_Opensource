/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __INTERNAL__SEC_QC_QCOM_WDT_CORE_H__
#define __INTERNAL__SEC_QC_QCOM_WDT_CORE_H__

struct msm_watchdog_data;

struct qc_wdt_core_drvdata {
	struct builder bd;
	struct msm_watchdog_data *wdog_dd;
	struct notifier_block nb_panic;
	struct notifier_block nb_wdt_bark;
	struct force_err_handle force_err_dp;
	struct force_err_handle force_err_wp;
};

#include <linux/samsung/debug/qcom/glue/sec_qc_glue_qcom_lpm.h>
#include <linux/samsung/debug/qcom/glue/sec_qc_glue_qcom_wdt_core.h>

#include <soc/qcom/watchdog.h>

#endif /* __INTERNAL__SEC_QC_QCOM_WDT_CORE_H__ */
