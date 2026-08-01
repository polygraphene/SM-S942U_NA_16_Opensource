load("@bazel_skylib//rules:write_file.bzl", "write_file")

common_configs = [
    "CONFIG_SPECTRA_ISP=y",
    "CONFIG_SPECTRA_ICP=y",
    "CONFIG_SPECTRA_JPEG=y",
    "CONFIG_SPECTRA_SENSOR=y",
    "CONFIG_SPECTRA_USE_RPMH_DRV_API=y",
    "CONFIG_SPECTRA_LLCC_STALING=y",
    "CONFIG_SPECTRA_QULTIVATE_API=y",
    "CONFIG_SPECTRA_SECURE_SCM_API=y",
    "CONFIG_SPECTRA_GET_IOMMU_FAULT_IDS=y",
    "CONFIG_SPECTRA_DMA_MAP_ATTRS=y",
    "CONFIG_SPECTRA_DMABUF_GET_FLAGS=y",
    "CONFIG_SPECTRA_SOC_QCOM_SOCINFO=y",
]

dependency_config = [
    "CONFIG_TARGET_SYNX_ENABLE=y",
    "CONFIG_INTERCONNECT_QCOM=y",
    "CONFIG_SPECTRA_DOMAIN_ID_SECURE_CAMERA=y",
    "CONFIG_SPECTRA_SECURE_CAMERA_25=y",
    "CONFIG_MSM_MMRM=y",
]

#project_configs = select({
#    # Project-specific configs
#    ":no_project": [],
#    ":pineapple": dependency_config + [
#        "CONFIG_SPECTRA_SECURE_CAMNOC_REG_UPDATE=y",
#    ],
#    ":sun": dependency_config + [
#        "CONFIG_SPECTRA_SECURE_CAMNOC_REG_UPDATE=y",
#    ],
#    ":canoe": dependency_config + [
#        "CONFIG_SPECTRA_POWER_DOMAIN_SET_HW_MODE=y",
#    ],
#})

canoe_config = dependency_config + [
    "CONFIG_SPECTRA_POWER_DOMAIN_SET_HW_MODE=y",
]

sec_common_configs = [
    "CONFIG_SAMSUNG_CAMERA=y",
    "CONFIG_CAMERA_FRAME_CNT_DBG=y",
    "CONFIG_CAMERA_SYSFS_V2=y",
    "CONFIG_SENSOR_RETENTION=y",
    "CONFIG_CAMERA_FRAME_CNT_CHECK=y",
    "CONFIG_SAMSUNG_FRONT_EEPROM=y",
    "CONFIG_SAMSUNG_REAR_DUAL=y",
    "CONFIG_USE_CAMERA_HW_BIG_DATA=y",
    "CONFIG_CAMERA_CDR_TEST=y",
    "CONFIG_CAMERA_HW_ERROR_DETECT=y",
    "CONFIG_SAMSUNG_DEBUG_HW_INFO=y",
    "CONFIG_SAMSUNG_ACTUATOR_READ_HALL_VALUE=y",
    "CONFIG_SAMSUNG_PMIC_FLASH=y",
    "CONFIG_SAMSUNG_FRONT_CAMERA_ACTUATOR=y",
    "CONFIG_SAMSUNG_DEBUG_SENSOR_I2C=y",
    "CONFIG_CAMERA_ADAPTIVE_MIPI=y",
    "CONFIG_CAMERA_RF_MIPI=y",
    "CONFIG_SAMSUNG_LPAI_OIS=y",
    "CONFIG_SAMSUNG_FRONT_AFCAL_M2=y",
]

project_configs = select({
    # Project-specific configs
    ":no_project": [],
    ":m1q_project": canoe_config + sec_common_configs + [
        "CONFIG_SEC_M1Q_PROJECT=y",
        "CONFIG_SAMSUNG_REAR_TRIPLE=y",
        "CONFIG_SAMSUNG_UW_CAMERA_ACTUATOR=y",
    ],
    ":m2q_project": canoe_config + sec_common_configs + [
        "CONFIG_SEC_M2Q_PROJECT=y",
        "CONFIG_SAMSUNG_REAR_TRIPLE=y",
        "CONFIG_SAMSUNG_UW_CAMERA_ACTUATOR=y",
        "CONFIG_SAMSUNG_READ_BPC_FROM_OTP=y",
#        "CONFIG_SAMSUNG_SENSOR_TEMP=y",
    ],
    ":m3q_project": canoe_config + sec_common_configs + [
        "CONFIG_SEC_M3Q_PROJECT=y",
        "CONFIG_SAMSUNG_REAR_TRIPLE=y",
        "CONFIG_SAMSUNG_REAR_QUADRA=y",
        "CONFIG_SAMSUNG_UW_CAMERA_ACTUATOR=y",
        "CONFIG_SAMSUNG_READ_BPC_FROM_OTP=y",
#        "CONFIG_SAMSUNG_WACOM_NOTIFIER=y",
    ],
    ":q8q_project": canoe_config + sec_common_configs + [
        "CONFIG_SEC_Q8Q_PROJECT=y",
        "CONFIG_SAMSUNG_READ_BPC_FROM_OTP=y",
        "CONFIG_SAMSUNG_REAR_TRIPLE=y",
        "CONFIG_SAMSUNG_UW_CAMERA_ACTUATOR=y",
        "CONFIG_SAMSUNG_FRONT_TOP=y",
        "CONFIG_SAMSUNG_FRONT_TOP_EEPROM=y",
    ],
    ":h8q_project": canoe_config + sec_common_configs + [
        "CONFIG_SEC_H8Q_PROJECT=y",
        "CONFIG_SAMSUNG_UW_CAMERA_ACTUATOR=y",
        "CONFIG_SAMSUNG_FRONT_TOP=y",
        "CONFIG_SAMSUNG_FRONT_TOP_EEPROM=y",
    ],
    ":b8q_project": canoe_config + sec_common_configs + [
        "CONFIG_SEC_B8Q_PROJECT=y",
    ],
    "//conditions:default": [],
})

"""
Return a label which defines a project-specific defconfig snippet to be
applied on top of the platform defconfig.
"""

def get_project_defconfig(target, variant):
    rule_name = "{}_{}_project_defconfig".format(target, variant)

    write_file(
        name = rule_name,
        out = "{}.generated".format(rule_name),
        content = common_configs + project_configs + [""],
    )

    return rule_name
