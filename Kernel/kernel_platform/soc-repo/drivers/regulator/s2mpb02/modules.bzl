load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/regulator/s2mpb02",
    name = "s2mpb02-regulator_mod",
    config = "CONFIG_REGULATOR_S2MPB02",
    srcs = [
        "s2mpb02-regulator.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
    ],
    qcom_deps = [
        "drivers/mfd/slsi/s2mpb02/mfd_s2mpb02_mod",
#if IS_ENABLED(CONFIG_REGULATOR_DEBUG_CONTROL)
        "drivers/regulator/debug-regulator",
#endif
#if IS_ENABLED(CONFIG_DRV_SAMSUNG_PMIC)
        "drivers/regulator/pmic_class/pmic_class_mod",
#endif
    ],
    out = "s2mpb02-regulator_mod.ko",
))
