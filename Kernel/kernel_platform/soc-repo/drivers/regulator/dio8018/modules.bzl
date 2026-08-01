load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/regulator/dio8018",
    name = "dio8018_mod",
    config = "CONFIG_REGULATOR_DIO8018",
    srcs = [
        "dio8018.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
    ],
    qcom_deps = [
#if IS_ENABLED(CONFIG_REGULATOR_DEBUG_CONTROL)
        "drivers/regulator/debug-regulator",
#endif
#if IS_ENABLED(CONFIG_DRV_SAMSUNG_PMIC)
        "drivers/regulator/pmic_class/pmic_class_mod",
#endif
    ],
    out = "dio8018_mod.ko",
))
