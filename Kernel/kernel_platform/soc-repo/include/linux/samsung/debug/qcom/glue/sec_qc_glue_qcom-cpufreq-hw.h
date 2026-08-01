/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2023-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_GLUE_QCOM_CPUFREQ_HW_H__
#define __SEC_QC_GLUE_QCOM_CPUFREQ_HW_H__

/* implemented @ drivers/cpufreq/qcom-cpufreq-hw.c */
extern int
qcom_cpufreq_hw_target_index_register_notifier(struct notifier_block *nb);
extern int
qcom_cpufreq_hw_target_index_unregister_notifier(struct notifier_block *nb);

#endif /* __SEC_QC_GLUE_QCOM_CPUFREQ_HW_H__ */
