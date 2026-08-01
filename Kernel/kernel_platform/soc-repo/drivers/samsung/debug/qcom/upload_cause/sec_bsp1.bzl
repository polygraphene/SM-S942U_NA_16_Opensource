# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_upload_cause_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_upload_cause",
        config = "CONFIG_SEC_QC_UPLOAD_CAUSE",
        srcs = [
            "drivers/samsung/debug/qcom/upload_cause/sec_qc_upload_cause.c",
        ],
        out = "sec_qc_upload_cause.ko",
        deps = [
            "drivers/samsung/debug/sec_crashkey_long",
            "drivers/samsung/debug/sec_upload_cause",
        ],
    )
