load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/knox/kg",
    name = "kg_drv",
    config = "CONFIG_KG_DRV",

    srcs = [
        "kg_main.c",
        "kg_main.h",
        "kg_key_info.c",
        "kg_key_info.h",
        "kg_resource_control.c",
        "kg_resource_control.h",
        "kg_resource_memory.c",
        "kg_ta_call.c",
        "kg_ta_call.h",
        "kg_dr.c",
        "kg_dr.h",
        "kg_dr_cert.h",
        "kg_x509_cert.c",
        "kg_x509_cert.h",
        "kg_kernel_api.c",
        "kg_kernel_api.h",
        "kg_netlink.c",
        "kg_netlink.h",
        "kg_log.h",
    ],

    conditional_srcs = {
        "CONFIG_KG_LOG":{
            True:[
                "kg_log.c",
            ],
        },
        "CONFIG_KG_RESOURCE_CPU":{
            True:[
                "kg_resource_cpu.c",
            ],
        },
        "CONFIG_QSEECOM_PROXY":{
            True:[
                "kg_ta_qsee.c",
            ],
        },
        "CONFIG_TZDEV":{
            True:[
                "kg_ta_tzdev.c",
            ],
        },
    },

    hdrs = [
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/tee/tzdev:tzdev",
    ],

    qcom_deps = [
        "drivers/misc/qseecom_proxy",
    ],

    out = "kg_drv.ko",
))
