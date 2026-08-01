# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_rst_exinfo_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_rst_exinfo",
        config = "CONFIG_SEC_QC_RST_EXINFO",
        srcs = [
            "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_arch_rst_exinfo_vh.c",
            "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_rst_exinfo_fault.c",
            "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_rst_exinfo_fault.h",
            "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_rst_exinfo.h",
            "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_rst_exinfo_main.c",
        ],
        conditional_srcs = {
            "CONFIG_ARM64": {
                True: [
                    "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_arm64_rst_exinfo.c",
                    "drivers/samsung/debug/qcom/rst_exinfo/sec_qc_arm64_rst_exinfo_vh.c",
                ],
            },
        },
        out = "sec_qc_rst_exinfo.ko",
        deps = [
            "drivers/samsung/debug/sec_log_buf",
        ],
    )
