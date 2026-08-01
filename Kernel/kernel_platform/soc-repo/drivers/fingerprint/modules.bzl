load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/fingerprint",
    name = "fingerprint_module_sysfs",
    config = "CONFIG_SENSORS_FINGERPRINT",
    srcs = [
        "fingerprint_sysfs.c",
    ],
    hdrs = [
        "fingerprint_sysfs.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],

    qcom_deps = [
    ],

    out = "fingerprint_module_sysfs.ko",
))