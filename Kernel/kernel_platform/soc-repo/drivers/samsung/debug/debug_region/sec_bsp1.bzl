# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_debug_region_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_debug_region",
        config = "CONFIG_SEC_DEBUG_REGION",
        srcs = [
            "drivers/samsung/debug/debug_region/sec_debug_region_cma_pool.c",
            "drivers/samsung/debug/debug_region/sec_debug_region_gen_pool.c",
            "drivers/samsung/debug/debug_region/sec_debug_region.h",
            "drivers/samsung/debug/debug_region/sec_debug_region_main.c",
            "drivers/samsung/debug/debug_region/sec_debug_region_pool.c",
            "drivers/samsung/debug/debug_region/sec_debug_region_slab_pool.c",
        ],
        out = "sec_debug_region.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
        ],
    )
