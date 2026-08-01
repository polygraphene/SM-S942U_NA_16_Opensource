# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_rdx_bootdev_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_rdx_bootdev",
        config = "CONFIG_SEC_RDX_BOOTDEV",
        srcs = [
            "drivers/samsung/debug/rdx_bootdev/sec_rdx_bootdev.c",
        ],
        out = "sec_rdx_bootdev.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
        ],
    )
