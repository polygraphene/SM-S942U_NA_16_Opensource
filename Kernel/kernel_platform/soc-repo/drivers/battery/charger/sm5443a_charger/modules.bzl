load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/charger/sm5443a_charger",
    name = "sm5443a-charger",
    config = "CONFIG_CHARGER_SM5443A",

    srcs = [
        "sm5443a_charger.c", "sm5443a_direct_charger.c",
    ],

    hdrs = [
        "sm5443a_charger.h",
        "sm5443a_direct_charger.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/common:sec-battery",
        KERNEL_ROOT + "/drivers/battery/common:sec-direct-charger",
        KERNEL_ROOT + "/drivers/battery/common:sec-pd",
        KERNEL_ROOT + "/drivers/usb/common/vbus_notifier:vbus_notifier",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],

    qcom_deps = [
        "drivers/battery/common/sec-battery",
        "drivers/battery/common/sec-direct-charger",
        "drivers/battery/common/sec-pd",
        "drivers/usb/common/vbus_notifier/vbus_notifier",
        "drivers/sti/abc/abc",
    ],

    out = "sm5443a-charger.ko",
))
