def register_modules(registry):
    registry.register(
        name = "drivers/adsp_factory/adsp_factory_module",
        out = "adsp_factory_module.ko",
        config = "CONFIG_ADSP_FACTORY",
        srcs = [
            # do not sort
            "drivers/adsp_factory/adsp_factory.c",
            "drivers/adsp_factory/ssc_core.c",
            "drivers/adsp_factory/adsp.h",
        ],
        conditional_srcs = {
            "CONFIG_LSM6DSO_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/lsm6dso_accel.c",
                    "drivers/adsp_factory/lsm6dso_gyro.c",
                ],
            },
            "CONFIG_SUPPORT_ACCEL_HIGHG": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/accel_highg_factory.c",
                ],
            },
            "CONFIG_AK09918_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/ak09918_mag.c",
                ],
            },
            "CONFIG_AK09920_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/ak09920_mag.c",
                ],
            },
            "CONFIG_LPS22HH_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/lps22hh_pressure.c",
                ],
            },
            "CONFIG_PRESSURE_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/pressure_factory.c",
                ],
            },
            "CONFIG_LIGHT_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/light_factory.c",
                ],
            },
            "CONFIG_PROX_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/prox_factory.c",
                ],
            },
            "CONFIG_SUPPORT_DUAL_6AXIS": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/lsm6dso_sub_accel.c",
                    "drivers/adsp_factory/lsm6dso_sub_gyro.c",
                ],
            },
            "CONFIG_SUPPORT_TRIPLE_6AXIS": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/sub2_accel.c",
                    "drivers/adsp_factory/sub2_gyro.c",
                ],
            },
            "CONFIG_SUPPORT_AK09973": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/ak09973_digital_hall.c",
                ],
            },
            "CONFIG_FLIP_COVER_DETECTOR_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/flip_cover_detector.c",
                ],
            },
            "CONFIG_BACKTAP_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/back_tap.c",
                ],
            },
            "CONFIG_SUPPORT_DUAL_MAG": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/mag_sub_factory.c",
                ],
            },
            "CONFIG_SUPPORT_ANALOG_HALL_FACTORY": {
                True: [
                    # do not sort
                    "drivers/adsp_factory/analog_hall.c",
                ],
            },
        },
        deps = [
            # do not sort
#            "drivers/remoteproc/qcom_q6v5",
#            "drivers/remoteproc/qcom_q6v5_pas",
            "drivers/remoteproc/qcom_pil_info",
            "drivers/sensors/sensors_core",
            "drivers/input/misc/hall/hall_ic_notifier_module",
            "drivers/sec_panel_notifier_v2/sec-panel-notifier-v2",
        ],
    )
