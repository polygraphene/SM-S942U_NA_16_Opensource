# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def sec_log_buf_module(registry):
    registry.register(
        arch_supported = ["all"],
        vendor_supported = ["all"],
        name = "drivers/samsung/debug/sec_log_buf",
        config = "CONFIG_SEC_LOG_BUF",
        srcs = [
            "drivers/samsung/debug/log_buf/sec_log_buf_ap_klog.c",
            "drivers/samsung/debug/log_buf/sec_log_buf_console.c",
            "drivers/samsung/debug/log_buf/sec_log_buf_debugfs.c",
            "drivers/samsung/debug/log_buf/sec_log_buf.h",
            "drivers/samsung/debug/log_buf/sec_log_buf_last_kmsg.c",
            "drivers/samsung/debug/log_buf/sec_log_buf_logger.c",
            "drivers/samsung/debug/log_buf/sec_log_buf_main.c",
            "drivers/samsung/debug/log_buf/sec_log_buf_tp_console.c",
        ],
        conditional_srcs = {
            "CONFIG_SEC_LOG_BUF_USING_KPROBE": {
                True: [
                    "drivers/samsung/debug/log_buf/sec_log_buf_kprobe.c",
                ],
            },
            "CONFIG_SEC_LOG_BUF_USING_VH_LOGBUF": {
                True: [
                    "drivers/samsung/debug/log_buf/sec_log_buf_vh_logbuf.c",
                ],
            },
        },
        out = "sec_log_buf.ko",
    )
