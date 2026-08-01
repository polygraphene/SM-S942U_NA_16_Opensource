# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_rbcmd_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_rbcmd",
        config = "CONFIG_SEC_QC_RBCMD",
        srcs = [
            "drivers/samsung/debug/qcom/reboot_cmd/sec_qc_rbcmd_command.c",
            "drivers/samsung/debug/qcom/reboot_cmd/sec_qc_rbcmd.h",
            "drivers/samsung/debug/qcom/reboot_cmd/sec_qc_rbcmd_main.c",
        ],
        out = "sec_qc_rbcmd.ko",
        deps = [
            "drivers/samsung/debug/sec_reboot_cmd",
        ],
    )
