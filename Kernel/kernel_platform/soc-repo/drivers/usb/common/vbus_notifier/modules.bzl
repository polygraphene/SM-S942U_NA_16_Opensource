load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/usb/common/vbus_notifier",
    name = "vbus_notifier",
    config = "CONFIG_VBUS_NOTIFIER",
    srcs = [
        "vbus_notifier.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "vbus_notifier.ko",
))
