load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/net/delayed_sack",
    name = "delayed_sack_drv",
    config = "CONFIG_DELAYED_SACK",
    srcs = [
        "delayed_sack.c",
        "delayed_sack.h"
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers"
    ],
    qcom_deps = [
    ],
    out = "delayed_sack_drv.ko",
))