# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_qc_dbg_partition_module(registry):
    registry.register(
        arch_supported = ["arm64"],
        vendor_supported = ["qemu", "qcom"],
        name = "drivers/samsung/debug/qcom/sec_qc_dbg_partition",
        config = "CONFIG_SEC_QC_DEBUG_PARTITION",
        srcs = [
            "drivers/samsung/debug/qcom/dbg_partition/sec_qc_dbg_partition.c",
            "drivers/samsung/debug/qcom/dbg_partition/sec_qc_dbg_partition.h",
        ],
        out = "sec_qc_dbg_partition.ko",
        deps = [
            "drivers/samsung/bsp/sec_blk_helper",
        ],
    )
