load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/nfc",
    name = "nfc_nxp_sec",
    config = "CONFIG_SAMSUNG_NFC",
    srcs = [
        "nxp_combined/nfc_wakelock.h",
        "nxp_combined/recovery_fw.c",
    ],

    hdrs = [
    ],

    conditional_srcs = {
        "CONFIG_NFC_SN2XX_ESE_SUPPORT":{
            True:[
                "nxp_combined/p73.c",
                "nxp_combined/p73.h",
                "nxp_combined/ese_reset.c",
                "nxp_combined/ese_reset.h",
            ],
        },
        "CONFIG_NFC_SN2XX":{
            True:[
                "nxp_combined/common_ese.c",
                "nxp_combined/common_ese.h",
                "nxp_combined/common.c",
                "nxp_combined/common.h",
                "nxp_combined/i2c_drv.c",
                "nxp_combined/i2c_drv.h",
            ],
        },
        "CONFIG_NXP_COLD_RESET":{
            True:[
                "nxp_combined/cold_reset.c",
                "nxp_combined/cold_reset.h",
            ],
        },
        "CONFIG_SEC_NFC_LOGGER":{
            True:[
                "nfc_logger/nfc_logger.c",
                "nfc_logger/nfc_logger.h",
            ],
        },
    },

    slsi_deps = [
        COMMON_ROOT+":exynos_soc_ddk_header",
        COMMON_ROOT+"/drivers/soc/samsung/exynos/esca:exynos-esca",
    ],

    qcom_deps = [
    ],

    out = "nfc_nxp_sec.ko",
))
