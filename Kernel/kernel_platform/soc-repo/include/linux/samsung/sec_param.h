/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2011-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __LEGACY__SEC_PARAM_H__
#define __LEGACY__SEC_PARAM_H__

#include <linux/samsung/bsp/sec_param.h>

static inline bool sec_get_param(size_t index, void *value)
{
	return sec_param_get(index, value);
}

static inline bool sec_set_param(size_t index, void *value)
{
	return sec_param_set(index, value);
}

#endif
