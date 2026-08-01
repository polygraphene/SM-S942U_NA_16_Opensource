# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_blk_helper_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/bsp/sec_blk_helper",
        config = "CONFIG_SEC_BLK_HELPER",
        srcs = [
            "drivers/samsung/bsp/blk_helper/sec_blk_helper.c",
        ],
        out = "sec_blk_helper.ko",
    )
