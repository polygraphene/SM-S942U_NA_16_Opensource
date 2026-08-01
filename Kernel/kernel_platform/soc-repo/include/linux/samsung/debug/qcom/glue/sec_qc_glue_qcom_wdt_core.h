/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2023-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_GLUE_QCOM_WDT_CORE_H__
#define __SEC_QC_GLUE_QCOM_WDT_CORE_H__

#include <linux/notifier.h>

/* implemented @drivers/soc/qcom/qcom_wdt_core.c */
extern int qcom_wdt_pet_register_notifier(struct notifier_block *nb);
extern int qcom_wdt_pet_unregister_notifier(struct notifier_block *nb);
extern int qcom_wdt_bark_register_notifier(struct notifier_block *nb);
extern int qcom_wdt_bark_unregister_notifier(struct notifier_block *nb);

#endif /* __SEC_QC_GLUE_QCOM_WDT_CORE_H__ */
