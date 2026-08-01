# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_upload_cause_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_upload_cause",
        config = "CONFIG_SEC_UPLOAD_CAUSE",
        srcs = [
            "drivers/samsung/debug/upload_cause/sec_upload_cause.c",
            "drivers/samsung/debug/upload_cause/sec_upload_cause.h",
        ],
        out = "sec_upload_cause.ko",
    )
