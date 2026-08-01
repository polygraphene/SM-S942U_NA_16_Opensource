def register_modules(registry):
    registry.register(
        name = "drivers/mfd/qcom-i2c-pmic",
        out = "qcom-i2c-pmic.ko",
        config = "CONFIG_MFD_I2C_PMIC",
        srcs = [
            # do not sort
            "drivers/mfd/qcom-i2c-pmic.c",
        ],
        deps = [
            # do not sort
            "drivers/base/regmap/qti-regmap-debugfs",
        ],
    )

    registry.register(
        name = "drivers/mfd/qcom-spmi-pmic",
        out = "qcom-spmi-pmic.ko",
        config = "CONFIG_MFD_SPMI_PMIC",
        srcs = [
            # do not sort
            "drivers/mfd/qcom-spmi-pmic.c",
        ],
        deps = [
            # do not sort
            "drivers/base/regmap/qti-regmap-debugfs",
        ],
    )

    registry.register(
        name = "drivers/mfd/qcom-pm8008",
        out = "qcom-pm8008.ko",
        config = "CONFIG_MFD_QCOM_PM8008",
        srcs = [
            # do not sort
            "drivers/mfd/qcom-pm8008.c",
        ],
        deps = [
            # do not sort
        ],
    )

    registry.register(
        name = "drivers/mfd/sec-ap-pmic",
        out = "sec-ap-pmic.ko",
        config = "CONFIG_SEC_AP_PMIC",
        srcs = [
            # do not sort
            "drivers/mfd/sec-ap-pmic.c",
        ],
        hdrs = [
            "include/linux/sec-ap-pmic.h",
            "include/linux/samsung/debug/sec_crashkey_long.h",
        ],
        deps = [
            # do not sort
            "drivers/samsung/bsp/sec_class",
            "drivers/soc/qcom/qcom_stats",
            "drivers/pinctrl/qcom/pinctrl-msm",
            "drivers/pinctrl/qcom/pinctrl-spmi-gpio",
            "drivers/input/misc/pm8941-pwrkey",
            "drivers/samsung/debug/sec_crashkey_long",
        ],
    )
