/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __INTERNAL__SEC_QC_HW_PARAM_BUFFERL_H__
#define __INTERNAL__SEC_QC_HW_PARAM_BUFFERL_H__

#include <linux/kernel.h>

struct qc_hw_param_buffer {
	char *str;
	size_t size;
	ssize_t len;
};

extern struct qc_hw_param_buffer *__qc_hw_param_buffer_alloc(void);
extern void __qc_hw_param_buffer_free(struct qc_hw_param_buffer *buffer);
extern void __qc_hw_param_printf(struct qc_hw_param_buffer *buffer,
				 const char *fmt, ...);
extern ssize_t __qc_hw_param_strncpy(struct qc_hw_param_buffer *buffer,
				     char *dest, size_t count);

#endif /* __INTERNAL__SEC_QC_HW_PARAM_BUFFERL_H__ */
