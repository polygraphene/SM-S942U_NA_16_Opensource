# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

load(
    ":drivers/samsung/bsp/sec_bsp1_bsp.bzl",
    "sec_bsp1_bsp",
)
load(
    ":drivers/samsung/debug/sec_bsp1_debug.bzl",
    "sec_bsp1_debug",
)

def bsp1_register_modules(bsp1_registry):
    sec_bsp1_bsp(bsp1_registry)
    sec_bsp1_debug(bsp1_registry)
