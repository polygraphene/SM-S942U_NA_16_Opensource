// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2010-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/kernel.h>

#include "sec_log_buf.h"

#define SZ_TASK_BUF 32
#define SZ_KMSG_BUF 256

struct log_buf_kmsg_ctx {
	char task[SZ_TASK_BUF];
	size_t task_len;
	char head[SZ_KMSG_BUF];
	size_t head_len;
	char *tail;
	size_t tail_len;
};

static DEFINE_PER_CPU(struct log_buf_kmsg_ctx, kmsg_ctx);
static DEFINE_PER_CPU(struct log_buf_kmsg_ctx, kmsg_ctx_irq);

static __always_inline size_t __log_buf_print_kmsg(unsigned int cpu, char *buf,
						   size_t sz_buf)
{
	struct kmsg_dump_iter *iter = &sec_log_buf->iter;
	size_t len;

	if (kmsg_dump_get_line(iter, true, buf, sz_buf, &len))
		return len;

	return 0;
}

static bool __log_buf_kmsg_check_level_text(struct log_buf_kmsg_ctx *ctx)
{
	char *head = ctx->head;
	char *endp;
	long l;

	if (head[0] != '<')
		return false;

	/* NOTE: simple_strto{?} fucnctions are not recommended for normal cases.
	 * Because the position of next token is requried, kstrto{?} functions
	 * can not be used or more complex implementation is needed.
	 */
	l = simple_strtol(&head[1], &endp, 10);
	if (!endp || endp[0] != '>')
		return false;

	return true;
}

static void __log_buf_kmsg_split(struct log_buf_kmsg_ctx *ctx)
{
	char *head = ctx->head;
	char *tail;
	const char *delim = "] ";
	size_t head_len;

	tail = strnstr(head, delim, SZ_KMSG_BUF);
	if (!tail) {
		ctx->tail = NULL;
		return;
	}

	tail = &tail[2];
	head_len = tail - head - 1;
	head[head_len] = '\0';

	ctx->tail = tail;
	ctx->tail_len = ctx->head_len - head_len - 1;

	ctx->head_len = head_len;
}

static __always_inline void __log_buf_kmg_print(struct log_buf_drvdata *drvdata,
						struct log_buf_kmsg_ctx *ctx)
{
	if (__log_buf_kmsg_check_level_text(ctx))
		__log_buf_kmsg_split(ctx);

	__log_buf_write(drvdata, ctx->head, ctx->head_len);
	if (ctx->tail) {
		__log_buf_write(drvdata, ctx->task, ctx->task_len);
		__log_buf_write(drvdata, ctx->tail, ctx->tail_len);
	}
}

static void notrace
__log_buf_store_from_kmsg_dumper(struct log_buf_drvdata *drvdata)
{
	unsigned int cpu;
	struct log_buf_kmsg_ctx *ctx_pcpu;

	cpu = get_cpu();

	if (in_irq())
		ctx_pcpu = this_cpu_ptr(&kmsg_ctx_irq);
	else
		ctx_pcpu = this_cpu_ptr(&kmsg_ctx);

	ctx_pcpu->head_len =
		__log_buf_print_kmsg(cpu, ctx_pcpu->head, SZ_KMSG_BUF);
	if (!ctx_pcpu->head_len)
		goto print_nothing;

	ctx_pcpu->task_len =
		__log_buf_print_process(cpu, ctx_pcpu->task, SZ_TASK_BUF);

	do {
		__log_buf_kmg_print(drvdata, ctx_pcpu);

		ctx_pcpu->head_len =
			__log_buf_print_kmsg(cpu, ctx_pcpu->head, SZ_KMSG_BUF);
	} while (ctx_pcpu->head_len);

print_nothing:
	put_cpu();
}

static void sec_log_buf_post_handle_on_vprintk_emit(struct kprobe *probe,
						    struct pt_regs *regs,
						    unsigned long flags)
{
	struct log_buf_drvdata *drvdata =
		container_of(probe, struct log_buf_drvdata, probe);

	__log_buf_store_from_kmsg_dumper(drvdata);
}

static int log_buf_logger_kprobe_probe(struct log_buf_drvdata *drvdata)
{
	struct kprobe *kp = &drvdata->probe;
	int err;

	kp->symbol_name = "vprintk_emit";
	kp->post_handler = sec_log_buf_post_handle_on_vprintk_emit;

	err = register_kprobe(kp);
	if (err)
		goto err_failed_to_register;

	return 0;

err_failed_to_register:
	return err;
}

static void log_buf_logger_kprobe_remove(struct log_buf_drvdata *drvdata)
{
	struct kprobe *kp = &drvdata->probe;

	unregister_kprobe(kp);
}

static const struct log_buf_logger log_buf_logger_kprobe = {
	.probe = log_buf_logger_kprobe_probe,
	.remove = log_buf_logger_kprobe_remove,
};

const struct log_buf_logger *__log_buf_logger_kprobe_creator(void)
{
	return &log_buf_logger_kprobe;
}
