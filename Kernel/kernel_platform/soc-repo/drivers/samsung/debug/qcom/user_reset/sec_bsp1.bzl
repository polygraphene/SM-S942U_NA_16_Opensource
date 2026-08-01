# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_user_reset_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_user_reset",
        config = "CONFIG_SEC_QC_USER_RESET",
        srcs = [
            "drivers/samsung/debug/qcom/user_reset/sec_qc_ap_health.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_auto_comment.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_fmm_lock.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_modem_reset_data.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_recovery_cause.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_history.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_klog.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_reason.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_rwc.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_summary.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_tzlog.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_store_lastkmsg.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_reset_soccp.c",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_user_reset.h",
            "drivers/samsung/debug/qcom/user_reset/sec_qc_user_reset_main.c",
        ],
        out = "sec_qc_user_reset.ko",
        deps = [
            "drivers/samsung/bsp/sec_class",
            "drivers/samsung/bsp/sec_param",
            "drivers/samsung/debug/qcom/sec_qc_dbg_partition",
            "drivers/samsung/debug/qcom/sec_qc_summary",
        ],
    )
