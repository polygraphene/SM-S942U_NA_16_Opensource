// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2019-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>

#include <linux/samsung/builder_pattern.h>
#include <linux/samsung/debug/sec_debug.h>

#include "sec_debug.h"

/* FIXME: backward compatibility. This value is always 1 */
static unsigned int reboot_multicmd = 1;
module_param_named(reboot_multicmd, reboot_multicmd, uint, 0644);

static unsigned int dump_sink;
static unsigned int *dump_sink_virt;

static int sec_debug_set_dump_sink(const char *val,
				   const struct kernel_param *kp)
{
	int ret = param_set_uint(val, kp);

	if (dump_sink_virt)
		*dump_sink_virt = dump_sink;

	return ret;
}

static int sec_debug_get_dump_sink(char *buffer, const struct kernel_param *kp)
{
	return param_get_uint(buffer, kp);
}

phys_addr_t sec_debug_get_dump_sink_phys(void)
{
	return virt_to_phys(dump_sink_virt);
}
EXPORT_SYMBOL_GPL(sec_debug_get_dump_sink_phys);

module_param_call(dump_sink, sec_debug_set_dump_sink, sec_debug_get_dump_sink,
		  &dump_sink, 0644);

int sec_debug_node_init_dump_sink(struct builder *bd)
{
	struct device *dev = bd->dev;

	dump_sink_virt = devm_kmalloc(dev, sizeof(*dump_sink_virt), GFP_KERNEL);
	if (!dump_sink_virt)
		return -ENOMEM;

	*dump_sink_virt = dump_sink;

	return 0;
}
