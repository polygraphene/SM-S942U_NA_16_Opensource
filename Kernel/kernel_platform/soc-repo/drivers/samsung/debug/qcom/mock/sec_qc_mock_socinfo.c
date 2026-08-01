// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2025-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/errno.h>
#include <linux/kernel.h>

uint32_t __weak socinfo_get_id(void)
{
	return (uint32_t)(-ENODEV);
}
EXPORT_SYMBOL_GPL(socinfo_get_id);
