# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_class_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/bsp/sec_class",
        config = "CONFIG_SEC_CLASS",
        srcs = [
            "drivers/samsung/bsp/class/sec_class.c",
        ],
        out = "sec_class.ko",
    )
