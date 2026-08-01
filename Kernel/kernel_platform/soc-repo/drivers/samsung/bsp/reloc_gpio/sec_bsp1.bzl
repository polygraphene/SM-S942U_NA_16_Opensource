# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_reloc_gpio_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/bsp/sec_reloc_gpio",
        config = "CONFIG_SEC_RELOC_GPIO",
        srcs = [
            "drivers/samsung/bsp/reloc_gpio/sec_reloc_gpio.c",
            "drivers/samsung/bsp/reloc_gpio/sec_reloc_gpio.h",
        ],
        out = "sec_reloc_gpio.ko",
        deps = [
            "drivers/samsung/bsp/sec_class",
        ],
    )
