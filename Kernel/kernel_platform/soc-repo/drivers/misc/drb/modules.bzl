load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/misc/drb",
    name = "drb",
    config = "CONFIG_DEV_RIL_BRIDGE",
    srcs = [
        "dev_ril_bridge.c"
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers"
    ],
    qcom_deps = [
    ],
    out = "drb.ko",
))