# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_crashkey_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_crashkey",
        config = "CONFIG_SEC_CRASHKEY",
        srcs = [
            "drivers/samsung/debug/crashkey/sec_crashkey.c",
            "drivers/samsung/debug/crashkey/sec_crashkey.h",
        ],
        out = "sec_crashkey.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
            "drivers/samsung/bsp/sec_key_notifier",
            "drivers/samsung/debug/sec_log_buf",
        ],
    )
