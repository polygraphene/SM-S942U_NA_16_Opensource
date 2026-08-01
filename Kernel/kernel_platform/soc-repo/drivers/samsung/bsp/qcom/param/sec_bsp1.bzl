# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_param_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/bsp/qcom/sec_qc_param",
        config = "CONFIG_SEC_QC_PARAM",
        srcs = [
            "drivers/samsung/bsp/qcom/param/sec_qc_param.c",
            "drivers/samsung/bsp/qcom/param/sec_qc_param.h",
        ],
        out = "sec_qc_param.ko",
        deps = [
            "drivers/samsung/bsp/sec_blk_helper",
            "drivers/samsung/bsp/sec_class",
            "drivers/samsung/bsp/sec_param",
        ],
    )
