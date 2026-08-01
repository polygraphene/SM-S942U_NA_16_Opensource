# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_qcom_wdt_core_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_qcom_wdt_core",
        config = "CONFIG_SEC_QC_QCOM_WDT_CORE",
        srcs = [
            "drivers/samsung/debug/qcom/wdt_core/sec_qc_qcom_wdt_core.c",
            "drivers/samsung/debug/qcom/wdt_core/sec_qc_qcom_wdt_core.h",
        ],
        conditional_srcs = {
            "CONFIG_SEC_BSP1_QEMU": {
                True: [
                    "include/soc/qcom/watchdog.h",
                ],
            }
        },
        out = "sec_qc_qcom_wdt_core.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
            "drivers/samsung/debug/qcom/sec_qc_rbcmd",
            "drivers/samsung/debug/qcom/sec_qc_upload_cause",
        ],
        deps_qemu = [
            "drivers/samsung/debug/qcom/sec_qc_mock",
        ],
        deps_qualcomm = [
            "drivers/cpuidle/governors/qcom_lpm",
            "drivers/soc/qcom/qcom_wdt_core",
        ],
    )
