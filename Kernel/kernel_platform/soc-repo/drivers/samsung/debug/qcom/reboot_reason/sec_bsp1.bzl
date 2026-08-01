# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_qcom_reboot_reason_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_qcom_reboot_reason",
        config = "CONFIG_SEC_QC_QCOM_REBOOT_REASON",
        srcs = [
            "drivers/samsung/debug/qcom/reboot_reason/sec_qc_qcom_reboot_reason.c",
        ],
        out = "sec_qc_qcom_reboot_reason.ko",
        deps = [
            "drivers/samsung/debug/qcom/sec_qc_rbcmd",
        ],
        deps_qemu = [
            "drivers/samsung/debug/qcom/sec_qc_mock",
        ],
        deps_qualcomm = [
            "drivers/power/reset/qcom-dload-mode"
        ],
    )
