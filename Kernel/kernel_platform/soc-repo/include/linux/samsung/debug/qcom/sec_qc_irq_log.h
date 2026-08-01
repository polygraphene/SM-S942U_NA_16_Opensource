/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_IRQ_LOG_H__
#define __SEC_QC_IRQ_LOG_H__

#include <dt-bindings/samsung/debug/qcom/sec_qc_irq_log.h>

#define SEC_QC_IRQ_LOG_MAX	512

#define IRQ_ENTRY		0x4945
#define IRQ_EXIT		0x4958

#define SOFTIRQ_ENTRY		0x5345
#define SOFTIRQ_EXIT		0x5358

struct sec_qc_irq_buf {
	u64 time;
	unsigned int irq;
	void *fn;
	const char *name;
	int en;
	int preempt_count;
	void *context;
	pid_t pid;
	unsigned int entry_exit;
};

struct sec_qc_irq_log_data {
	unsigned int idx;
	struct sec_qc_irq_buf buf[SEC_QC_IRQ_LOG_MAX];
} ____cacheline_aligned_in_smp;

#endif /* __SEC_QC_IRQ_LOG_H__ */
