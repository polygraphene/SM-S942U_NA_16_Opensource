/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2015-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_SMEM_H__
#define __SEC_QC_SMEM_H__

#define __SEC_QC_SMEM_LPDDR_INDIRECT
#include "sec_qc_smem_lpddr.h"
#undef __SEC_QC_SMEM_LPDDR_INDIRECT

/* NOTE: this data type will be reference in sec_qc_smem_id_vendor*_type.h
 * files.
 */
typedef struct {
	uint64_t magic;
	uint64_t version;
} sec_smem_header_t;

#include "sec_qc_smem_id_vendor0_type.h"
#include "sec_qc_smem_id_vendor1_type.h"

#define SMEM_ID_VENDOR0 134
#define SMEM_ID_VENDOR1 135
#define SMEM_ID_VENDOR2 136

#endif /* __SEC_QC_SMEM_H__ */
