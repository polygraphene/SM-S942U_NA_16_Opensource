# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_arm64_ap_context_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/arm64/sec_arm64_ap_context",
        config = "CONFIG_SEC_ARM64_AP_CONTEXT",
        srcs = [
            "drivers/samsung/debug/arm64/ap_context/sec_arm64_ap_context.c",
        ],
        out = "sec_arm64_ap_context.ko",
        deps = [
            "drivers/samsung/debug/sec_debug_region",
        ],
    )
