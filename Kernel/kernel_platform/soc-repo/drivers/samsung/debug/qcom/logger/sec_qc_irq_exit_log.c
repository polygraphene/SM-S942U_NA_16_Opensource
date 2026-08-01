// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/init.h>
#include <linux/kernel.h>

#include <linux/samsung/builder_pattern.h>
#include <linux/samsung/debug/sec_debug_region.h>
#include <linux/samsung/debug/qcom/sec_qc_irq_exit_log.h>

#include "sec_qc_logger.h"

struct qc_logger_irq_exit_log_private {
	struct sec_qc_irq_exit_log_data *log_data;
};

static inline struct qc_logger_irq_exit_log_private *
__bd_to_irq_exit_log_private(struct builder *bd)
{
	struct qc_logger *logger = container_of(bd, struct qc_logger, bd);

	return logger->private;
}

static __always_inline void
__irq_exit_log(struct sec_qc_irq_exit_log_data *log_data, unsigned int irq,
	       u64 start_time)
{
	struct sec_qc_irq_exit_buf *irq_exit_buf;
	int cpu = smp_processor_id();
	unsigned int i;

	i = ++(log_data[cpu].idx) & (SEC_QC_IRQ_EXIT_LOG_MAX - 1);
	irq_exit_buf = &log_data[cpu].buf[i];

	irq_exit_buf->irq = irq;
	irq_exit_buf->time = start_time;
	irq_exit_buf->end_time = __qc_logger_cpu_clock(cpu);
	irq_exit_buf->elapsed_time = irq_exit_buf->end_time - start_time;
	irq_exit_buf->pid = current->pid;
}

static noinline int __irq_exit_log_init_irq_exit_log_data(struct builder *bd)
{
	struct qc_logger *logger = container_of(bd, struct qc_logger, bd);
	struct device *dev = logger->drvdata->bd.dev;
	struct sec_dbg_region_client *client = logger->drvdata->client;
	struct sec_qc_irq_exit_log_data *log_data;
	struct qc_logger_irq_exit_log_private *private;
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

static noinline size_t
sec_qc_irq_exit_log_get_data_size(struct qc_logger *logger)
{
	return sizeof(struct sec_qc_irq_exit_log_data) * num_possible_cpus();
}

static const struct dev_builder __irq_exit_log_dev_builder[] = {
	DEVICE_BUILDER(__irq_exit_log_init_irq_exit_log_data, NULL),
};

static int sec_qc_irq_exit_log_probe(struct qc_logger *logger)
{
	return __qc_logger_sub_module_probe(
		logger, __irq_exit_log_dev_builder,
		ARRAY_SIZE(__irq_exit_log_dev_builder));
}

static void sec_qc_irq_exit_log_remove(struct qc_logger *logger)
{
	__qc_logger_sub_module_remove(logger, __irq_exit_log_dev_builder,
				      ARRAY_SIZE(__irq_exit_log_dev_builder));
}

struct qc_logger __qc_logger_irq_exit_log = {
	.get_data_size = sec_qc_irq_exit_log_get_data_size,
	.probe = sec_qc_irq_exit_log_probe,
	.remove = sec_qc_irq_exit_log_remove,
	.unique_id = SEC_QC_IRQ_EXIT_LOG_MAGIC,
};
