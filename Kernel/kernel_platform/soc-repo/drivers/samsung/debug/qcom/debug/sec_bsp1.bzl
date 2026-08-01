# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_debug_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_debug",
        config = "CONFIG_SEC_QC_DEBUG",
        srcs = [
            "drivers/samsung/debug/qcom/debug/sec_qc_arch_vendor_hooks.c",
            "drivers/samsung/debug/qcom/debug/sec_qc_boot_stat.c",
            "drivers/samsung/debug/qcom/debug/sec_qc_cp_dump_encrypt.c",
            "drivers/samsung/debug/qcom/debug/sec_qc_debug_external.h",
            "drivers/samsung/debug/qcom/debug/sec_qc_debug.h",
            "drivers/samsung/debug/qcom/debug/sec_qc_debug_lpm_log.c",
            "drivers/samsung/debug/qcom/debug/sec_qc_debug_main.c",
            "drivers/samsung/debug/qcom/debug/sec_qc_debug_reboot.c",
            "drivers/samsung/debug/qcom/debug/sec_qc_force_err.c",
        ],
        conditional_srcs = {
            "CONFIG_ARM64": {
                True: [
                    "drivers/samsung/debug/qcom/debug/sec_qc_arm64_vendor_hooks.c",
                ],
            },
            "CONFIG_SEC_BSP1_QEMU": {
                True: [
                    "include/soc/qcom/watchdog.h",
                ],
            }
        },
        out = "sec_qc_debug.ko",
        deps = [
            "drivers/samsung/debug/sec_boot_stat",
            "drivers/samsung/debug/sec_debug",
            "drivers/samsung/debug/sec_log_buf",
            "drivers/samsung/bsp/sec_param",
            "drivers/samsung/debug/qcom/sec_qc_dbg_partition",
        ],
        deps_qemu = [
            "drivers/samsung/debug/qcom/sec_qc_mock",
        ],
        deps_qualcomm = [
            "drivers/firmware/qcom/qcom-scm",
            "drivers/soc/qcom/qcom_wdt_core",
        ],
    )
