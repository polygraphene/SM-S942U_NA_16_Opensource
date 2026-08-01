# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

# FIXME: This is a mirage of the original file without modifications
# from common.
# We have to find right way to use srsc from common in soc-repo.

def sec_mirage_modules(registry):
    __i2c_algo_bit_module(registry)
    __i2c_gpio_module(registry)
    __softdog_module(registry)

def __i2c_algo_bit_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/i2c/algos/i2c-algo-bit",
        config = "CONFIG_I2C_ALGOBIT",
        srcs = [
            "drivers/samsung/bsp/mirage/i2c-algo-bit.c",
        ],
        out = "i2c-algo-bit.ko",
    )

def __i2c_gpio_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/i2c/busses/i2c-gpio",
        config = "CONFIG_I2C_GPIO",
        srcs = [
            "drivers/samsung/bsp/mirage/i2c-gpio.c",
        ],
        out = "i2c-gpio.ko",
        deps = [
            "drivers/i2c/algos/i2c-algo-bit",
        ],
    )

def __softdog_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/watchdog/softdog",
        config = "CONFIG_SOFT_WATCHDOG",
        srcs = [
            "drivers/samsung/bsp/mirage/softdog.c",
        ],
        out = "softdog.ko",
    )
