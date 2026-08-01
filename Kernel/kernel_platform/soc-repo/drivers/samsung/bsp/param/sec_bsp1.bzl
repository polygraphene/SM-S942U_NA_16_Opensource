# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_param_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/bsp/sec_param",
        config = "CONFIG_SEC_PARAM",
        srcs = [
            "drivers/samsung/bsp/param/sec_param.c",
        ],
        out = "sec_param.ko",
    )
