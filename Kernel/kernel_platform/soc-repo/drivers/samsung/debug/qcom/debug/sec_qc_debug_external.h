/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2023-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __INTERNAL__SEC_QC_DEBUG_EXTERNAL_H__
#define __INTERNAL__SEC_QC_DEBUG_EXTERNAL_H__

#include <soc/qcom/watchdog.h>

/* NOTE: defined in linux/firmware/qcom/qcom_scm.h */
extern int qcom_scm_sec_wdog_trigger(void);
extern bool qcom_scm_is_secure_wdog_trigger_available(void);

#endif /* __INTERNAL__SEC_QC_DEBUG_EXTERNAL_H__ */
