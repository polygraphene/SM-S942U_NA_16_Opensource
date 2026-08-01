# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_soc_id_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_soc_id",
        config = "CONFIG_SEC_QC_SOC_ID",
        srcs = [
            "drivers/samsung/debug/qcom/soc_id/sec_qc_soc_id.c",
            "drivers/samsung/debug/qcom/soc_id/sec_qc_soc_id.h",
        ],
        out = "sec_qc_soc_id.ko",
        deps = [
            "drivers/samsung/bsp/sec_class",
        ],
    )
