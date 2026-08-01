// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2020-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/kdebug.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/panic_notifier.h>
#include <linux/platform_device.h>

#include <asm/kexec.h>

#include <trace/hooks/debug.h>

#include <linux/samsung/builder_pattern.h>
#include <linux/samsung/debug/sec_arm64_ap_context.h>
#include <linux/samsung/debug/sec_debug_region.h>

#define __ap_context_read_special_reg(x)                 \
	({                                               \
		uint64_t val;                            \
		asm volatile("mrs %0, " #x : "=r"(val)); \
		val;                                     \
	})

struct ap_context_drvdata {
	struct builder bd;
	const char *name;
	uint32_t unique_id;
	struct sec_dbg_region_client *client;
	struct sec_arm64_ap_context *ctx;
	struct notifier_block nb_die;
	struct notifier_block nb_panic;
};

enum {
	TYPE_VH_IPI_STOP = 0,
	/* */
	TYPE_VH_MAX,
	TYPE_VH_UNKNOWN = -EINVAL,
};

static __always_inline void
__ap_context_save_core_extra_regs(struct sec_arm64_ap_context *ctx)
{
	uint64_t pstate, which_el;
	uint64_t *regs = &ctx->core_extra_regs[0];

	pstate = __ap_context_read_special_reg(CurrentEl);
	which_el = pstate & PSR_MODE_MASK;

	regs[IDX_CORE_EXTRA_SP_EL0] = __ap_context_read_special_reg(sp_el0);

	if (which_el >= PSR_MODE_EL2t) {
		regs[IDX_CORE_EXTRA_SP_EL1] =
			__ap_context_read_special_reg(sp_el1);
		regs[IDX_CORE_EXTRA_ELR_EL1] =
			__ap_context_read_special_reg(elr_el1);
		regs[IDX_CORE_EXTRA_SPSR_EL1] =
			__ap_context_read_special_reg(spsr_el1);
		regs[IDX_CORE_EXTRA_SP_EL2] =
			__ap_context_read_special_reg(sp_el2);
		regs[IDX_CORE_EXTRA_ELR_EL2] =
			__ap_context_read_special_reg(elr_el2);
		regs[IDX_CORE_EXTRA_SPSR_EL2] =
			__ap_context_read_special_reg(spsr_el2);
	}
}

static __always_inline void
__ap_context_save_mmu_regs(struct sec_arm64_ap_context *ctx)
{
	uint64_t *mmu = &ctx->mmu_regs[0];

	mmu[IDX_MMU_TTBR0_EL1] = __ap_context_read_special_reg(TTBR0_EL1);
	mmu[IDX_MMU_TTBR1_EL1] = __ap_context_read_special_reg(TTBR1_EL1);
	mmu[IDX_MMU_TCR_EL1] = __ap_context_read_special_reg(TCR_EL1);
	mmu[IDX_MMU_MAIR_EL1] = __ap_context_read_special_reg(MAIR_EL1);
	mmu[IDX_MMU_AMAIR_EL1] = __ap_context_read_special_reg(AMAIR_EL1);
}

static ssize_t __ap_context_unique_id_to_type(uint32_t unique_id)
{
	ssize_t type;

	switch (unique_id) {
	case SEC_ARM64_VH_IPI_STOP_MAGIC:
		type = TYPE_VH_IPI_STOP;
		break;
	default:
		type = TYPE_VH_UNKNOWN;
		break;
	}

	return type;
}

static noinline int __ap_context_parse_dt_name(struct builder *bd,
					       struct device_node *np)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);

	return of_property_read_string(np, "sec,name", &drvdata->name);
}

static noinline int __ap_context_parse_dt_unique_id(struct builder *bd,
						    struct device_node *np)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	u32 unique_id;
	int err;

	err = of_property_read_u32(np, "sec,unique_id", &unique_id);
	if (err)
		return -EINVAL;

	drvdata->unique_id = (uint32_t)unique_id;

	return 0;
}

static const struct dt_builder __ap_context_dt_builder[] = {
	DT_BUILDER(__ap_context_parse_dt_name),
	DT_BUILDER(__ap_context_parse_dt_unique_id),
};

static noinline int __ap_context_parse_dt(struct builder *bd)
{
	return sec_director_parse_dt(bd, __ap_context_dt_builder,
				     ARRAY_SIZE(__ap_context_dt_builder));
}

static noinline int __ap_context_alloc_client(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	size_t size = sizeof(struct sec_arm64_ap_context) * num_possible_cpus();
	struct sec_dbg_region_client *client;
	ssize_t type;

	type = __ap_context_unique_id_to_type(drvdata->unique_id);
	if (type >= TYPE_VH_MAX || type == TYPE_VH_UNKNOWN)
		return -ERANGE;

	client = sec_dbg_region_alloc(drvdata->unique_id, size);
	if (PTR_ERR(client) == -EBUSY)
		return -EPROBE_DEFER;
	else if (IS_ERR_OR_NULL(client))
		return -ENOMEM;

	client->name = drvdata->name;
	drvdata->client = client;
	drvdata->ctx = (struct sec_arm64_ap_context *)client->virt;

	return 0;
}

static noinline void __ap_context_free_client(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	ssize_t type;

	type = __ap_context_unique_id_to_type(drvdata->unique_id);

	sec_dbg_region_free(drvdata->client);
}

static void __trace_android_vh_ipi_stop(void *__ctx, struct pt_regs *regs)
{
	struct sec_arm64_ap_context *ctx_arr = __ctx;
	int cpu = smp_processor_id();
	struct sec_arm64_ap_context *ctx = &ctx_arr[cpu];

	if (ctx->used)
		return;

	crash_setup_regs(&ctx->core_regs, regs);
	__ap_context_save_core_extra_regs(ctx);
	__ap_context_save_mmu_regs(ctx);

	ctx->used = true;

	pr_emerg("context saved (CPU:%d)\n", cpu);
}

static noinline int __ap_context_register_vh(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	ssize_t type;
	int err;

	type = __ap_context_unique_id_to_type(drvdata->unique_id);
	if (type >= TYPE_VH_MAX || type == TYPE_VH_UNKNOWN)
		return -ERANGE;

	switch (type) {
	case TYPE_VH_IPI_STOP:
		err = register_trace_android_vh_ipi_stop(
			__trace_android_vh_ipi_stop, drvdata->ctx);
		break;
	default:
		err = -EINVAL;
	}

	return err;
}

static noinline void __ap_context_unregister_vh(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	struct device *dev = bd->dev;
	ssize_t type;

	type = __ap_context_unique_id_to_type(drvdata->unique_id);
	if (type >= TYPE_VH_MAX || type == TYPE_VH_UNKNOWN) {
		dev_warn(dev, "invalid type number - %zd\n", type);
		return;
	}

	switch (type) {
	case TYPE_VH_IPI_STOP:
		unregister_trace_android_vh_ipi_stop(
			__trace_android_vh_ipi_stop, drvdata->ctx);
		break;
	default:
		dev_warn(dev, "%zd is not a valid vendor hook\n", type);
	}
}

static __always_inline void
__ap_context_hack_core_regs_for_panic(struct pt_regs *regs)
{
	/* FIXME: stack is corrupted by another callees of 'panic'. */
	regs->sp = (uintptr_t)__builtin_frame_address(3);
	regs->regs[29] = (uintptr_t)__builtin_frame_address(3);
	regs->regs[30] =
		(uintptr_t)__builtin_return_address(2) - AARCH64_INSN_SIZE;
	regs->pc = (uintptr_t)__builtin_return_address(2) - AARCH64_INSN_SIZE;
}

static int sec_arm64_ap_context_on_panic(struct notifier_block *nb,
						 unsigned long l, void *d)
{
	struct ap_context_drvdata *drvdata =
		container_of(nb, struct ap_context_drvdata, nb_panic);
	struct sec_arm64_ap_context *__ctx = drvdata->ctx;
	struct sec_arm64_ap_context *ctx;
	int cpu;

	if (!__ctx)
		return NOTIFY_DONE;

	cpu = smp_processor_id();
	ctx = &__ctx[cpu];

	if (ctx->used)
		return NOTIFY_DONE;

	crash_setup_regs(&ctx->core_regs, NULL);
	__ap_context_hack_core_regs_for_panic(&ctx->core_regs);
	__ap_context_save_core_extra_regs(ctx);
	__ap_context_save_mmu_regs(ctx);

	ctx->used = true;

	pr_emerg("context saved (CPU:%d)\n", cpu);

	return NOTIFY_OK;
}

static noinline int __ap_context_register_panic_notifier(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	struct notifier_block *nb = &drvdata->nb_panic;

	nb->notifier_call = sec_arm64_ap_context_on_panic;
	nb->priority = 0x7FFFFFFF;

	return atomic_notifier_chain_register(&panic_notifier_list, nb);
}

static noinline void __ap_context_unregister_panic_notifier(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	struct notifier_block *nb = &drvdata->nb_panic;

	atomic_notifier_chain_unregister(&panic_notifier_list, nb);
}

static int sec_arm64_ap_context_on_die(struct notifier_block *this,
				       unsigned long l, void *data)
{
	struct ap_context_drvdata *drvdata =
		container_of(this, struct ap_context_drvdata, nb_die);
	struct die_args *args = data;
	struct pt_regs *regs = args->regs;
	struct sec_arm64_ap_context *__ctx = drvdata->ctx;
	struct sec_arm64_ap_context *ctx;
	int cpu;

	if (!__ctx)
		return NOTIFY_DONE;

	cpu = smp_processor_id();
	ctx = &__ctx[cpu];

	if (ctx->used)
		return NOTIFY_DONE;

	crash_setup_regs(&ctx->core_regs, regs);
	__ap_context_save_core_extra_regs(ctx);
	__ap_context_save_mmu_regs(ctx);

	ctx->used = true;

	pr_emerg("context saved (CPU:%d)\n", cpu);

	return NOTIFY_OK;
}

static noinline int __ap_context_register_die_notifier(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	struct notifier_block *nb = &drvdata->nb_die;

	nb->notifier_call = sec_arm64_ap_context_on_die;

	return register_die_notifier(nb);
}

static noinline void __ap_context_unregister_die_notifier(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	struct notifier_block *nb = &drvdata->nb_die;

	unregister_die_notifier(nb);
}

static noinline int __ap_context_probe_epilog(struct builder *bd)
{
	struct ap_context_drvdata *drvdata =
		container_of(bd, struct ap_context_drvdata, bd);
	struct device *dev = bd->dev;

	dev_set_drvdata(dev, drvdata);

	return 0;
}

static int __ap_context_probe(struct platform_device *pdev,
			      const struct dev_builder *builder, ssize_t n)
{
	struct device *dev = &pdev->dev;
	struct ap_context_drvdata *drvdata;

	drvdata = devm_kzalloc(dev, sizeof(*drvdata), GFP_KERNEL);
	if (!drvdata)
		return -ENOMEM;

	drvdata->bd.dev = dev;

	return sec_director_probe_dev(&drvdata->bd, builder, n);
}

static void __ap_context_remove(struct platform_device *pdev,
				const struct dev_builder *builder, ssize_t n)
{
	struct ap_context_drvdata *drvdata = platform_get_drvdata(pdev);

	sec_director_destruct_dev(&drvdata->bd, builder, n, n);
}

static const struct dev_builder __ap_context_dev_builder[] = {
	DEVICE_BUILDER(__ap_context_parse_dt, NULL),
	DEVICE_BUILDER(__ap_context_alloc_client, __ap_context_free_client),
	DEVICE_BUILDER(__ap_context_register_vh, __ap_context_unregister_vh),
	DEVICE_BUILDER(__ap_context_register_panic_notifier,
		       __ap_context_unregister_panic_notifier),
	DEVICE_BUILDER(__ap_context_register_die_notifier,
		       __ap_context_unregister_die_notifier),
	DEVICE_BUILDER(__ap_context_probe_epilog, NULL),
};

static int sec_ap_context_probe(struct platform_device *pdev)
{
	return __ap_context_probe(pdev, __ap_context_dev_builder,
				  ARRAY_SIZE(__ap_context_dev_builder));
}

static void sec_ap_context_remove(struct platform_device *pdev)
{
	__ap_context_remove(pdev, __ap_context_dev_builder,
			    ARRAY_SIZE(__ap_context_dev_builder));
}

static const struct of_device_id sec_ap_context_match_table[] = {
	{ .compatible = "samsung,arm64-ap_context" },
	{},
};
MODULE_DEVICE_TABLE(of, sec_ap_context_match_table);

static struct platform_driver sec_ap_context_driver = {
	.driver = {
		.name = "sec,arm64-ap_context",
		.of_match_table = of_match_ptr(sec_ap_context_match_table),
	},
	.probe = sec_ap_context_probe,
	.remove = sec_ap_context_remove,
};

static int __init sec_ap_context_init(void)
{
	return platform_driver_register(&sec_ap_context_driver);
}
arch_initcall(sec_ap_context_init);

static void __exit sec_ap_context_exit(void)
{
	platform_driver_unregister(&sec_ap_context_driver);
}
module_exit(sec_ap_context_exit);

MODULE_AUTHOR("Samsung Electronics");
MODULE_DESCRIPTION("AP CORE/MMU context snaphot (ARM64)");
MODULE_LICENSE("GPL v2");
