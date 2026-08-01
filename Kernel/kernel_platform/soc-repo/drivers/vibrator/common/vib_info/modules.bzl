load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/vibrator/common/vib_info",
    name = "vibrator_info",
    config = "CONFIG_VIBRATOR_VIB_INFO",
    srcs = [
        "vibrator_vib_info.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "vibrator_info.ko",
))
