/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_IRQ_EXIT_LOG_H__
#define __SEC_QC_IRQ_EXIT_LOG_H__

#include <dt-bindings/samsung/debug/qcom/sec_qc_irq_exit_log.h>

#define SEC_QC_IRQ_EXIT_LOG_MAX		512

struct sec_qc_irq_exit_buf {
	unsigned int irq;
	u64 time;
	u64 end_time;
	u64 elapsed_time;
	pid_t pid;
};

struct sec_qc_irq_exit_log_data {
	unsigned int idx;
	struct sec_qc_irq_exit_buf buf[SEC_QC_IRQ_EXIT_LOG_MAX];
} ____cacheline_aligned_in_smp;

#endif /* __SEC_QC_IRQ_EXIT_LOG_H__ */
