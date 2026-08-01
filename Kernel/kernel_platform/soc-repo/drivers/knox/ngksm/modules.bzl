load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/knox/ngksm",
    name = "ngksm",
    config = "CONFIG_NGKSM",

    srcs = [
        "ngk_hypervisor_detector.c",
        "ngk_hypervisor_detector.h",
        "ngksm_common.h",
        "ngksm_kernel_api.c",
        "ngksm_main.c",
        "ngksm_netlink.c",
        "ngksm_netlink.h",
        "ngksm_rate_limit.c",
        "ngksm_rate_limit.h",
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
	],

    out = "ngksm.ko",
))
