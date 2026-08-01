load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/charger/max77775_charger",
    name = "max77775-charger",
    config = "CONFIG_CHARGER_MAX77775",

    srcs = [
        "max77775_charger.c",
    ],

    hdrs = [
        "max77775_charger.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/common:sec-battery",
        KERNEL_ROOT + "/drivers/battery/core:sb-core",
        KERNEL_ROOT + "/drivers/mfd/maxim:mfd_max77775",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
        KERNEL_ROOT + "/drivers/usb/typec/maxim:pdic_max77775",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],

    qcom_deps = [
        "drivers/battery/common/sec-battery",
        "drivers/battery/core/sb-core",
        "drivers/mfd/maxim/mfd_max77775",
        "drivers/usb/notify/usb_notify_layer",
        "drivers/usb/typec/maxim/pdic_max77775",
        "drivers/sti/abc/abc",
    ],

    out = "max77775-charger.ko",
))
