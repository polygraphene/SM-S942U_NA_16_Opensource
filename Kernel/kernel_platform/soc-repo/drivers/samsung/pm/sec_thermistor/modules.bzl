load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/samsung/pm/sec_thermistor",
    name = "sec_thermistor",
    config = "CONFIG_SEC_PM_THERMISTOR",
    srcs = [
        "sec_thermistor.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
    ],
    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
    ],
    out = "sec_thermistor.ko",
))
