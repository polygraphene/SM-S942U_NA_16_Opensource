load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/fingerprint/qfs4008",
    name = "fingerprint_module",
    config = "CONFIG_SENSORS_QFS4008",
    srcs = [
        "fingerprint_common.c",
        "fingerprint_common_ap.c",
        "qfs4008_common.c",
    ],
    hdrs = [
        "fingerprint.h",
        "fingerprint_common.h",
        "qfs4008_common.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        COMMON_ROOT + ":exynos_soc_ddk_header",
        KERNEL_ROOT + "/drivers/fingerprint:fingerprint_module_sysfs",
        COMMON_ROOT + "/drivers/soc/samsung/exynos/pm_qos:exynos-pm-qos",
    ],

    qcom_deps = [
        "drivers/fingerprint/fingerprint_module_sysfs",
    ],

    out = "fingerprint_module.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/fingerprint/qfs4008",
    name = "fingerprint_qfsspi",
    config = "CONFIG_SENSORS_QFS4008",
    srcs = [
        "qfs4008_spidev.c",
    ],
    hdrs = [
        "fingerprint.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],

    qcom_deps = [
    ],

    out = "fingerprint_qfsspi.ko",
))
