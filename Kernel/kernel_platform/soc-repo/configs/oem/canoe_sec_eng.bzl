# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

canoe_sec_eng_config = {
    "CONFIG_SEC_BUILD_VARIANT_USER": "n",
    "CONFIG_SEC_BUILD_VARIANT_USERDEBUG": "n",
    "CONFIG_SEC_BUILD_VARIANT_ENG": "y",
    "CONFIG_USB_PHY_TUNING_QCOM": "y",
    # POWER
    "CONFIG_SEC_GPIO_DVS": "m",
    # CHARGING
    "CONFIG_ENG_BATTERY_CONCEPT": "y",
    "CONFIG_SEC_CDSP_NO_CRASH_FOR_ENG": "y",
    #PCIE
    "CONFIG_SEC_PCIE_DEV": "y",
}
