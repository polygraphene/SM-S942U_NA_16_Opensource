# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_logger_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_logger",
        config = "CONFIG_SEC_QC_LOGGER",
        srcs = [
            "drivers/samsung/debug/qcom/logger/sec_qc_irq_exit_log.c",
            "drivers/samsung/debug/qcom/logger/sec_qc_irq_log.c",
            "drivers/samsung/debug/qcom/logger/sec_qc_logger.h",
            "drivers/samsung/debug/qcom/logger/sec_qc_logger_main.c",
            "drivers/samsung/debug/qcom/logger/sec_qc_sched_log.c",
        ],
        out = "sec_qc_logger.ko",
        deps = [
            "drivers/samsung/debug/sec_debug_region",
        ],
    )
