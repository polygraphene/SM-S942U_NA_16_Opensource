# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_smem_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_smem",
        config = "CONFIG_SEC_QC_SMEM",
        srcs = [
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_external.h",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem.h",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_id_vendor0.h",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_id_vendor1.c",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_id_vendor1.h",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_id_vendor1_v5.c",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_id_vendor1_v6.c",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_id_vendor1_v7.c",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_logger.c",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_lpddr.c",
            "drivers/samsung/debug/qcom/smem/sec_qc_smem_main.c",
        ],
        out = "sec_qc_smem.ko",
        deps = [
            "drivers/samsung/debug/qcom/sec_qc_user_reset",
        ],
        deps_qemu = [
            "drivers/samsung/debug/qcom/sec_qc_mock",
        ],
        deps_qualcomm = [
            "drivers/soc/qcom/smem",
        ],
    )
