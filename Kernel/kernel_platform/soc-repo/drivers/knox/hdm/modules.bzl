load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/knox/hdm",
    name = "hdm",
    config = "CONFIG_HDM",

    srcs = [
        "main.c",
        "hdm_log.h"
    ],

    conditional_srcs = {
        "CONFIG_UH":{
            True:[
                "uh_entry.S",
                "uh.h",
            ],
        },
    },

    hdrs = [
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        EXTERNAL_MODULE+"/bsp/class:sec_class",
    ],

	qcom_deps = [
        "drivers/samsung/bsp/sec_class",
        "drivers/soc/qcom/secure_buffer",
        "drivers/firmware/qcom/qcom-scm",
    ],

    out = "hdm.ko",
))