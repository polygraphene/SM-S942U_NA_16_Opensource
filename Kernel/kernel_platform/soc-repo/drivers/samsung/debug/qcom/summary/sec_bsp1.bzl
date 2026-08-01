# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_summary_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_summary",
        config = "CONFIG_SEC_QC_SUMMARY",
        srcs = [
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_aplpm.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_coreinfo.h",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_debug_kinfo.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_dump_sink.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_external.h",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary.h",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_kallsyms.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_kconst.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_ksyms.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_main.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_mock.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_sched_log.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_task.c",
            "drivers/samsung/debug/qcom/summary/sec_qc_summary_var_mon.h",
        ],
        conditional_srcs = {
            "CONFIG_ARM64": {
                True: [
                    "drivers/samsung/debug/qcom/summary/sec_qc_summary_arm64_ap_context.c",
                    "drivers/samsung/debug/qcom/summary/sec_qc_summary_coreinfo.c",
                    "drivers/samsung/debug/qcom/summary/sec_qc_summary_var_mon.c",
                ],
            },
            "CONFIG_SEC_BSP1_QEMU": {
                True: [
                    "include/soc/qcom/watchdog.h",
                ],
            }
        },
        out = "sec_qc_summary.ko",
        deps = [
            "drivers/samsung/debug/sec_debug",
            "drivers/samsung/debug/sec_debug_region",
            "drivers/samsung/debug/arm64/sec_arm64_ap_context",
            "drivers/samsung/debug/qcom/sec_qc_logger",
        ],
        deps_qemu = [
            "drivers/samsung/debug/qcom/sec_qc_mock",
        ],
        deps_qualcomm = [
            "drivers/soc/qcom/debug_symbol",
            "drivers/soc/qcom/memory_dump_v2",
            "drivers/soc/qcom/smem",
            "drivers/soc/qcom/qcom_wdt_core",
            "kernel/sched/walt/sched-walt",
        ],
    )
