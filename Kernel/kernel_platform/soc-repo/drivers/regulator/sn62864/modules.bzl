load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/regulator/sn62864",
    name = "sn62864_mod",
    config = "CONFIG_REGULATOR_SN62864",
    srcs = [
        "sn62864-regulator.c",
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
    out = "sn62864_mod.ko",
))
