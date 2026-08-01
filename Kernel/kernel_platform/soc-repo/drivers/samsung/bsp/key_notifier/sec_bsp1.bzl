# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_key_notifier_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/bsp/sec_key_notifier",
        config = "CONFIG_SEC_KEY_NOTIFIER",
        srcs = [
            "drivers/samsung/bsp/key_notifier/sec_key_notifier.c",
        ],
        out = "sec_key_notifier.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
        ],
    )
