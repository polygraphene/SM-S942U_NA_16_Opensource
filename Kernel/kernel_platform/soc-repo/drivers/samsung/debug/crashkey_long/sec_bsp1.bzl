# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_crashkey_long_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_crashkey_long",
        config = "CONFIG_SEC_CRASHKEY_LONG",
        srcs = [
            "drivers/samsung/debug/crashkey_long/sec_crashkey_long.c",
            "drivers/samsung/debug/crashkey_long/sec_crashkey_long.h",
        ],
        out = "sec_crashkey_long.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
            "drivers/samsung/bsp/sec_key_notifier",
        ],
    )
