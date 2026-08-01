/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __SEC_QC_SCHED_LOG_H__
#define __SEC_QC_SCHED_LOG_H__

#include <dt-bindings/samsung/debug/qcom/sec_qc_sched_log.h>

#define SEC_QC_SCHED_LOG_MAX	512

struct sec_qc_sched_buf {
	u64 time;
	union {
		char comm[TASK_COMM_LEN];
		u64 addr;
	};
	pid_t pid;
	struct task_struct *task;
	char prev_comm[TASK_COMM_LEN];
	int prio;
	pid_t prev_pid;
	int prev_prio;
	int prev_state;
};

struct sec_qc_sched_log_data {
	unsigned int idx;
	struct sec_qc_sched_buf buf[SEC_QC_SCHED_LOG_MAX];
} ____cacheline_aligned_in_smp;

#endif /* __SEC_QC_SCHED_LOG_H__ */
