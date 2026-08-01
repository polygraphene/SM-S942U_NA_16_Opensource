# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def register_modules(registry):
    registry.register(
        name = "drivers/samsung/power/sec_pm_regulator",
        out = "sec_pm_regulator.ko",
        config = "CONFIG_SEC_PM_REGULATOR",
        srcs = [
            # do not sort
            "drivers/samsung/power/sec_pm_regulator.c",
        ],
    )

    registry.register(
        name = "drivers/samsung/power/sec_pm_log",
        out = "sec_pm_log.ko",
        config = "CONFIG_SEC_PM_LOG",
        srcs = [
            # do not sort
            "drivers/samsung/power/sec_pm_log.c",
        ],
    )
