# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def register_modules(registry):
    registry.register(
	name = "drivers/samsung/ipc/sec_ipc_tiantong",
        out = "sec_ipc_tiantong.ko",
        config = "CONFIG_SEC_IPC_TIANTONG",
        srcs = [
            # do not sort
            "drivers/samsung/ipc/sec_ipc_tiantong.c",
            "drivers/samsung/ipc/sec_ipc_tiantong.h",
        ],
        deps = [
            # do not sort
            "drivers/samsung/debug/qcom/sec_qc_smem",
            "drivers/soc/qcom/smem",
	],
    )
