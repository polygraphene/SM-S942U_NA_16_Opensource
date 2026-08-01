// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/errno.h>
#include <linux/kernel.h>

int __weak qcom_scm_sec_wdog_trigger(void)
{
	return -ENODEV;
}
EXPORT_SYMBOL_GPL(qcom_scm_sec_wdog_trigger);

bool __weak qcom_scm_is_secure_wdog_trigger_available(void)
{
	return false;
}
EXPORT_SYMBOL_GPL(qcom_scm_is_secure_wdog_trigger_available);
