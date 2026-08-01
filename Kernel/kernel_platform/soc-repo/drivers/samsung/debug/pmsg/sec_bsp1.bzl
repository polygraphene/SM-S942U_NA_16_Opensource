# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_pmsg_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_pmsg",
        config = "CONFIG_SEC_PMSG",
        srcs = [
            "drivers/samsung/debug/pmsg/sec_pmsg.c",
            "drivers/samsung/debug/pmsg/sec_pmsg.h",
        ],
        out = "sec_pmsg.ko",
        deps = [
            "drivers/samsung/debug/sec_boot_stat",
            "drivers/samsung/debug/sec_debug",
        ],
    )
