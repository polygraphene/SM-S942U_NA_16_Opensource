load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/nfc/snvm",
    name = "snvm",
    config = "CONFIG_STAR_K250A_LEGO",
    srcs = ["sec_k250a.h"],

    hdrs = [],

    conditional_srcs = {
        "CONFIG_SEC_SNVM_PLATFORM_DRV": {
            True: ["sec_k250a_plat.c"],
            False: [
                "sec_star.c",
                "sec_star.h",
                "protocol/ese_data.c",
                "protocol/ese_data.h",
                "protocol/ese_memory.c",
                "protocol/ese_memory.h",
                "protocol/ese_iso7816_t1.c",
                "protocol/ese_iso7816_t1.h",
                "protocol/ese_log.h",
                "protocol/ese_error.h",
                "protocol/ese_protocol.h",
                "hal/ese_i2c.c",
                "hal/ese_i2c.h",
                "hal/ese_spi.c",
                "hal/ese_spi.h",
                "hal/ese_hal.c",
                "hal/ese_hal.h",
                "sec_k250a.c"
            ]
        }
    },

    slsi_deps = [
    ],

    qcom_deps = [
    ],

    out = "snvm.ko",
))
