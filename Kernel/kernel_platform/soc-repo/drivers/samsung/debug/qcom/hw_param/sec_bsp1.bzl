# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_hw_param_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_hw_param",
        config = "CONFIG_SEC_QC_HW_PARAM",
        srcs = [
            "drivers/samsung/debug/qcom/hw_param/sec_qc_ap_health.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_ap_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_ddr_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_errp_extra.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_extra_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_extra_proc.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_extrb_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_extrc_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_extrm_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_extrt_info.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_hw_param_buffer.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_hw_param_buffer.h",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_hw_param_external.h",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_hw_param.h",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_hw_param_main.c",
            "drivers/samsung/debug/qcom/hw_param/sec_qc_last_dcvs.c",
        ],
        out = "sec_qc_hw_param.ko",
        deps = [
            "drivers/samsung/bsp/sec_class",
            "drivers/samsung/debug/qcom/sec_qc_dbg_partition",
            "drivers/samsung/debug/qcom/sec_qc_smem",
            "drivers/samsung/debug/qcom/sec_qc_upload_cause",
            "drivers/samsung/debug/qcom/sec_qc_user_reset",
        ],
        deps_qemu = [
            "drivers/samsung/debug/qcom/sec_qc_mock",
        ],
        deps_qualcomm = [
            "drivers/soc/qcom/socinfo",
        ],
    )
