# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_reboot_cmd_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_reboot_cmd",
        config = "CONFIG_SEC_REBOOT_CMD",
        srcs = [
            "drivers/samsung/debug/reboot_cmd/sec_reboot_cmd.c",
            "drivers/samsung/debug/reboot_cmd/sec_reboot_cmd.h",
        ],
        out = "sec_reboot_cmd.ko",
    )
