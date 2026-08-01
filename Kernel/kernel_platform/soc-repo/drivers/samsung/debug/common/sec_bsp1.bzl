# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_debug_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_debug",
        config = "CONFIG_SEC_DEBUG",
        srcs = [
            "drivers/samsung/debug/common/sec_ap_serial.c",
            "drivers/samsung/debug/common/sec_debug.h",
            "drivers/samsung/debug/common/sec_debug_main.c",
            "drivers/samsung/debug/common/sec_debug_node.c",
            "drivers/samsung/debug/common/sec_debug_show_stat.c",
            "drivers/samsung/debug/common/sec_panic_with_reason.c",
        ],
        conditional_srcs = {
            "CONFIG_SEC_FORCE_ERR": {
                True: [
                    "drivers/samsung/debug/common/sec_force_err.c",
                ],
            },
        },
        out = "sec_debug.ko",
    )
