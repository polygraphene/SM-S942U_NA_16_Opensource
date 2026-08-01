/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2023-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_GLUE_SMEM_H__
#define __SEC_QC_GLUE_SMEM_H__

#include <linux/err.h>
#include <linux/errno.h>

#ifndef QCOM_SMEM_HOST_ANY
#define QCOM_SMEM_HOST_ANY -1
#endif

/* implemented @ drivers/soc/qcom/smsm.c */
extern int qcom_smem_alloc(unsigned int host, unsigned int item, size_t size);
extern void *qcom_smem_get(unsigned int host, unsigned int item, size_t *size);
extern phys_addr_t qcom_smem_virt_to_phys(void *p);

#endif /* __SEC_QC_GLUE_SMEM_H__ */
