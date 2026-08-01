# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_arm64_fsimd_debug_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/arm64/sec_arm64_fsimd_debug",
        config = "CONFIG_SEC_ARM64_FSIMD_DEBUG",
        srcs = [
            "drivers/samsung/debug/arm64/fsimd_debug/sec_arm64_fsimd_debug.h",
            "drivers/samsung/debug/arm64/fsimd_debug/sec_arm64_fsimd_debug_main.c",
            "drivers/samsung/debug/arm64/fsimd_debug/sec_arm64_fsimd_save_state.S",
        ],
        out = "sec_arm64_fsimd_debug.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
        ],
    )
