// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>

#include <trace/events/irq.h>

#include <linux/samsung/builder_pattern.h>
#include <linux/samsung/debug/qcom/sec_qc_irq_log.h>
#include <linux/samsung/debug/sec_debug_region.h>

#include "sec_qc_logger.h"

struct qc_logger_irq_log_private {
	struct sec_qc_irq_log_data *log_data;
};

static inline struct qc_logger_irq_log_private *
__bd_to_irq_log_private(struct builder *bd)
{
	struct qc_logger *logger = container_of(bd, struct qc_logger, bd);

	return logger->private;
}

static __always_inline void __irq_log(struct sec_qc_irq_log_data *log_data,
				      unsigned int irq, void *fn,
				      const char *name, unsigned int en)
{
	struct sec_qc_irq_buf *irq_buf;
	int cpu = smp_processor_id();
	unsigned int i;

	i = ++(log_data[cpu].idx) & (SEC_QC_IRQ_LOG_MAX - 1);
	irq_buf = &log_data[cpu].buf[i];

	irq_buf->time = __qc_logger_cpu_clock(cpu);
	irq_buf->irq = irq;
	irq_buf->fn = fn;
	irq_buf->name = name;
	irq_buf->en = irqs_disabled();
	irq_buf->preempt_count = preempt_count();
	irq_buf->context = &cpu;
	irq_buf->pid = current->pid;
	irq_buf->entry_exit = en;
}

static int __irq_log_init_irq_log_data(struct builder *bd)
{
	struct qc_logger *logger = container_of(bd, struct qc_logger, bd);
	struct device *dev = logger->drvdata->bd.dev;
	struct sec_dbg_region_client *client = logger->drvdata->client;
	struct sec_qc_irq_log_data *log_data;
	struct qc_logger_irq_log_private *private;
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

static void sec_qc_trace_irq_handler_entry(void *__log_data, int irq,
					   struct irqaction *action)
{
	struct sec_qc_irq_log_data *log_data = __log_data;

	__irq_log(log_data, irq, action->handler, (char *)action->name,
		  IRQ_ENTRY);
}

static int __irq_log_register_trace_irq_handler_entry(struct builder *bd)
{
	struct qc_logger_irq_log_private *private = __bd_to_irq_log_private(bd);

	return register_trace_irq_handler_entry(sec_qc_trace_irq_handler_entry,
						private->log_data);
}

static void __irq_log_unregister_trace_irq_handler_entry(struct builder *bd)
{
	struct qc_logger_irq_log_private *private = __bd_to_irq_log_private(bd);

	unregister_trace_irq_handler_entry(sec_qc_trace_irq_handler_entry,
					   private->log_data);
}

static void sec_qc_trace_irq_handler_exit(void *__log_data, int irq,
					  struct irqaction *action, int res)
{
	struct sec_qc_irq_log_data *log_data = __log_data;

	__irq_log(log_data, irq, action->handler, (char *)action->name,
		  IRQ_EXIT);
}

static int __irq_log_register_trace_irq_handler_exit(struct builder *bd)
{
	struct qc_logger_irq_log_private *private = __bd_to_irq_log_private(bd);

	return register_trace_irq_handler_exit(sec_qc_trace_irq_handler_exit,
					       private->log_data);
}

static void __irq_log_unregister_trace_irq_handler_exit(struct builder *bd)
{
	struct qc_logger_irq_log_private *private = __bd_to_irq_log_private(bd);

	unregister_trace_irq_handler_exit(sec_qc_trace_irq_handler_exit,
					  private->log_data);
}

static size_t sec_qc_irq_log_get_data_size(struct qc_logger *logger)
{
	return sizeof(struct sec_qc_irq_log_data) * num_possible_cpus();
}

static const struct dev_builder __irq_log_dev_builder[] = {
	DEVICE_BUILDER(__irq_log_init_irq_log_data, NULL),
};

static const struct dev_builder __irq_log_dev_builder_trace[] = {
	DEVICE_BUILDER(__irq_log_register_trace_irq_handler_entry,
		       __irq_log_unregister_trace_irq_handler_entry),
	DEVICE_BUILDER(__irq_log_register_trace_irq_handler_exit,
		       __irq_log_unregister_trace_irq_handler_exit),
};

static int sec_qc_irq_log_probe(struct qc_logger *logger)
{
	int err =
		__qc_logger_sub_module_probe(logger, __irq_log_dev_builder,
					     ARRAY_SIZE(__irq_log_dev_builder));
	if (err)
		return err;

	return __qc_logger_sub_module_probe(
		logger, __irq_log_dev_builder_trace,
		ARRAY_SIZE(__irq_log_dev_builder_trace));
}

static void sec_qc_irq_log_remove(struct qc_logger *logger)
{
	__qc_logger_sub_module_remove(logger, __irq_log_dev_builder,
				      ARRAY_SIZE(__irq_log_dev_builder));

	__qc_logger_sub_module_remove(logger, __irq_log_dev_builder_trace,
				      ARRAY_SIZE(__irq_log_dev_builder_trace));
}

struct qc_logger __qc_logger_irq_log = {
	.get_data_size = sec_qc_irq_log_get_data_size,
	.probe = sec_qc_irq_log_probe,
	.remove = sec_qc_irq_log_remove,
	.unique_id = SEC_QC_IRQ_LOG_MAGIC,
};
