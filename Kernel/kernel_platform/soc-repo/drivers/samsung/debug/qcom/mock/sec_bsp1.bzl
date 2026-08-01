# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_mock_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu"],
        name = "drivers/samsung/debug/qcom/sec_qc_mock",
        config = "CONFIG_SEC_QC_MOCK",
        srcs = [
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_debug_symbol.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock.h",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_main.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_memory_dump_v2.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_qcom-cpufreq-hw.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_qcom-dload-mode.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_qcom_lpm.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_qcom_scm.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_qcom_wdt_core.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_smem.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_socinfo.c",
            "drivers/samsung/debug/qcom/mock/sec_qc_mock_walt.c",
        ],
        out = "sec_qc_mock.ko",
    )
