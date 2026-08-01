# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

# common
load(":drivers/samsung/bsp/blk_helper/sec_bsp1.bzl", "sec_blk_helper_module")
load(":drivers/samsung/bsp/class/sec_bsp1.bzl", "sec_class_module")
load(":drivers/samsung/bsp/mirage/sec_bsp1.bzl", "sec_mirage_modules")
load(":drivers/samsung/bsp/key_notifier/sec_bsp1.bzl", "sec_key_notifier_module")
load(":drivers/samsung/bsp/param/sec_bsp1.bzl", "sec_param_module")
load(":drivers/samsung/bsp/qcom/param/sec_bsp1.bzl", "sec_qc_param_module")
load(":drivers/samsung/bsp/reloc_gpio/sec_bsp1.bzl", "sec_reloc_gpio_module")

def sec_bsp1_bsp(registry):
    # common
    sec_blk_helper_module(registry)
    sec_class_module(registry)
    sec_key_notifier_module(registry)
    sec_param_module(registry)
    sec_reloc_gpio_module(registry)

    # vendor - qcom
    sec_qc_param_module(registry)

    # vendor - mirage from common
    sec_mirage_modules(registry)