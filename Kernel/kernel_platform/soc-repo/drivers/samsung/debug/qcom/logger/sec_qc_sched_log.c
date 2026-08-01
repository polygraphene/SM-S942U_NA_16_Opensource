// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/init.h>
#include <linux/kdebug.h>
#include <linux/kernel.h>
#include <linux/notifier.h>
#include <linux/sched.h>
#include <linux/panic_notifier.h>
#include <linux/workqueue.h>

#include <trace/events/sched.h>
#include <trace/events/workqueue.h>

#include <linux/samsung/builder_pattern.h>
#include <linux/samsung/debug/sec_debug_region.h>
#include <linux/samsung/debug/qcom/sec_qc_sched_log.h>

#include "sec_qc_logger.h"

struct qc_logger_sched_log_private {
	struct sec_qc_sched_log_data *log_data;
	struct notifier_block die_nb;
	struct notifier_block panic_nb;
};

static inline struct qc_logger_sched_log_private *
__bd_to_sched_log_private(struct builder *bd)
{
	struct qc_logger *logger = container_of(bd, struct qc_logger, bd);

	return logger->private;
}

static __always_inline void strcpy_task_comm(char *dst, char *src)
{
	if (TASK_COMM_LEN == 16) {
		struct __task_comm {
			uint64_t l;
			uint64_t h;
		} __aligned(8);
		struct __task_comm *__dst;
		struct __task_comm *__src;

		__dst = (void *)dst;
		__src = (void *)src;
		__dst->l = __src->l;
		__dst->h = __src->h;
	} else
		memcpy(dst, src, TASK_COMM_LEN);
}

static __always_inline long get_switch_state(bool preempt,
					     struct task_struct *p)
{
	return preempt ? TASK_RUNNING | TASK_STATE_MAX : p->__state;
}

static void sec_qc_trace_sched_switch(void *__sched_log_data, bool preempt,
				      struct task_struct *prev,
				      struct task_struct *next,
				      unsigned int prev_state)
{
	struct sec_qc_sched_log_data *log_data = __sched_log_data;
	struct sec_qc_sched_buf *sched_buf;
	int cpu = smp_processor_id();
	unsigned int i;

	i = ++(log_data[cpu].idx) & (SEC_QC_SCHED_LOG_MAX - 1);
	sched_buf = &log_data[cpu].buf[i];

	sched_buf->time = __qc_logger_cpu_clock(cpu);

	strcpy_task_comm(sched_buf->comm, next->comm);
	sched_buf->pid = next->pid;
	sched_buf->task = next;
	strcpy_task_comm(sched_buf->prev_comm, prev->comm);
	sched_buf->prio = next->prio;
	sched_buf->prev_pid = prev->pid;
	sched_buf->prev_state = get_switch_state(preempt, prev);
	sched_buf->prev_prio = prev->prio;
}

static noinline int __sched_log_init_sched_log_data(struct builder *bd)
{
	struct qc_logger *logger = container_of(bd, struct qc_logger, bd);
	struct device *dev = logger->drvdata->bd.dev;
	struct sec_dbg_region_client *client = logger->drvdata->client;
	struct sec_qc_sched_log_data *log_data;
	struct qc_logger_sched_log_private *private;
	int cpu;

	log_data = (void *)client->virt;
	if (IS_ERR_OR_NULL(log_data))
		return -EFAULT;

	private = devm_kzalloc(dev, sizeof(*private), GFP_KERNEL);
	if (!private)
		return -ENOMEM;

	for_each_possible_cpu(cpu) {
		log_data[cpu].idx = -1;
	}

	private->log_data = log_data;
	logger->private = private;

	return 0;
}

static int notrace __sched_log_msg(struct sec_qc_sched_log_data *log_data,
				   char *fmt, ...)
{
	struct sec_qc_sched_buf *sched_buf;
	int cpu = smp_processor_id();
	int r;
	int i;
	va_list args;

	i = ++(log_data[cpu].idx) & (SEC_QC_SCHED_LOG_MAX - 1);
	sched_buf = &log_data[cpu].buf[i];

	va_start(args, fmt);
	r = vsnprintf(sched_buf->comm, sizeof(sched_buf->comm), fmt, args);
	va_end(args);

	sched_buf->time = __qc_logger_cpu_clock(cpu);
	sched_buf->task = NULL;
	sched_buf->pid = current->pid;

	return r;
}

static noinline int __sched_log_register_trace_sched_switch(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);

	return register_trace_sched_switch(sec_qc_trace_sched_switch,
					   private->log_data);
}

static noinline void
__sched_log_unregister_trace_sched_switch(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);

	unregister_trace_sched_switch(sec_qc_trace_sched_switch,
				      private->log_data);
}

static void sec_qc_trace_workqueue_execute_start(void *__log_data,
						 struct work_struct *work)
{
	struct sec_qc_sched_log_data *log_data = __log_data;
	struct sec_qc_sched_buf *sched_buf;
	int cpu = smp_processor_id();
	int i;

	i = ++(log_data[cpu].idx) & (SEC_QC_SCHED_LOG_MAX - 1);
	sched_buf = &log_data[cpu].buf[i];

	sched_buf->addr = (uintptr_t)work->func;
	sched_buf->time = __qc_logger_cpu_clock(cpu);
	sched_buf->task = NULL;
	sched_buf->pid = current->pid;
}

static noinline int
__sched_log_register_trace_workqueue_execute_start(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);

	return register_trace_workqueue_execute_start(
		sec_qc_trace_workqueue_execute_start, private->log_data);
}

static noinline void
__sched_log_unregister_trace_workqueue_execute_start(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);

	unregister_trace_workqueue_execute_start(
		sec_qc_trace_workqueue_execute_start, private->log_data);
}

static size_t sec_qc_shed_log_get_data_size(struct qc_logger *logger)
{
	return sizeof(struct sec_qc_sched_log_data) * num_possible_cpus();
}

static int sec_qc_sched_log_die_notifier_call(struct notifier_block *this,
					      unsigned long l, void *d)
{
	struct qc_logger_sched_log_private *private =
		container_of(this, struct qc_logger_sched_log_private, die_nb);

	__sched_log_msg(private->log_data, "!!die!!");
	__sched_log_msg(private->log_data, "!!die!!");

	return NOTIFY_OK;
}

static noinline int __sched_log_register_die_handle(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);
	struct notifier_block *die_nb = &private->die_nb;

	die_nb->notifier_call = sec_qc_sched_log_die_notifier_call;
	die_nb->priority = 0x7FFFFFFF; /* most high priority */

	return register_die_notifier(die_nb);
}

static noinline void __sched_log_unregister_die_handle(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);

	unregister_die_notifier(&private->die_nb);
}

static int sec_qc_sched_log_panic_notifier_call(struct notifier_block *this,
						unsigned long l, void *d)
{
	struct qc_logger_sched_log_private *private = container_of(
		this, struct qc_logger_sched_log_private, panic_nb);

	__sched_log_msg(private->log_data, "!!panic!!");
	__sched_log_msg(private->log_data, "!!panic!!");

	return NOTIFY_OK;
}

static noinline int __sched_log_register_panic_handle(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);
	struct notifier_block *panic_nb = &private->panic_nb;

	panic_nb->notifier_call = sec_qc_sched_log_panic_notifier_call;
	panic_nb->priority = 0x7FFFFFFF; /* most high priority */

	return atomic_notifier_chain_register(&panic_notifier_list, panic_nb);
}

static noinline void __sched_log_unregister_panic_handle(struct builder *bd)
{
	struct qc_logger_sched_log_private *private =
		__bd_to_sched_log_private(bd);
	struct notifier_block *panic_nb = &private->panic_nb;

	atomic_notifier_chain_unregister(&panic_notifier_list, panic_nb);
}

static const struct dev_builder __sched_log_dev_builder[] = {
	DEVICE_BUILDER(__sched_log_init_sched_log_data, NULL),
};

static const struct dev_builder __sched_log_dev_builder_trace[] = {
	DEVICE_BUILDER(__sched_log_register_trace_sched_switch,
		       __sched_log_unregister_trace_sched_switch),
	DEVICE_BUILDER(__sched_log_register_trace_workqueue_execute_start,
		       __sched_log_unregister_trace_workqueue_execute_start),
	DEVICE_BUILDER(__sched_log_register_die_handle,
		       __sched_log_unregister_die_handle),
	DEVICE_BUILDER(__sched_log_register_panic_handle,
		       __sched_log_unregister_panic_handle),
};

static int sec_qc_sched_log_probe(struct qc_logger *logger)
{
	int err = __qc_logger_sub_module_probe(
		logger, __sched_log_dev_builder,
		ARRAY_SIZE(__sched_log_dev_builder));
	if (err)
		return err;

	return __qc_logger_sub_module_probe(
		logger, __sched_log_dev_builder_trace,
		ARRAY_SIZE(__sched_log_dev_builder_trace));
}

static void sec_qc_sched_log_remove(struct qc_logger *logger)
{
	__qc_logger_sub_module_remove(
		logger, __sched_log_dev_builder_trace,
		ARRAY_SIZE(__sched_log_dev_builder_trace));

	__qc_logger_sub_module_remove(logger, __sched_log_dev_builder,
				      ARRAY_SIZE(__sched_log_dev_builder));
}

struct qc_logger __qc_logger_sched_log = {
	.get_data_size = sec_qc_shed_log_get_data_size,
	.probe = sec_qc_sched_log_probe,
	.remove = sec_qc_sched_log_remove,
	.unique_id = SEC_QC_SCHED_LOG_MAGIC,
};
