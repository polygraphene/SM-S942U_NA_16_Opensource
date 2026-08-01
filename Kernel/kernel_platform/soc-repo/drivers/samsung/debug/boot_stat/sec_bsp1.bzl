# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_boot_stat_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_boot_stat",
        config = "CONFIG_SEC_BOOT_STAT",
        srcs = [
            "drivers/samsung/debug/boot_stat/sec_boot_stat.h",
            "drivers/samsung/debug/boot_stat/sec_boot_stat_main.c",
            "drivers/samsung/debug/boot_stat/sec_boot_stat_proc.c",
            "drivers/samsung/debug/boot_stat/sec_boot_stat_proc.h",
            "drivers/samsung/debug/boot_stat/sec_enh_boot_time_proc.c",
            "drivers/samsung/debug/boot_stat/sec_enh_boot_time_proc.h",
        ],
        out = "sec_boot_stat.ko",
        deps = [
            "drivers/samsung/bsp/sec_class",
        ],
    )
