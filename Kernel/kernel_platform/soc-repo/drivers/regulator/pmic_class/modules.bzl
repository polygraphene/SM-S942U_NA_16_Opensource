load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/regulator/pmic_class",
    name = "pmic_class_mod",
    config = "CONFIG_DRV_SAMSUNG_PMIC",
    srcs = [
        "pmic_class.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
    ],
    qcom_deps = [
    ],
    out = "pmic_class_mod.ko",
))
