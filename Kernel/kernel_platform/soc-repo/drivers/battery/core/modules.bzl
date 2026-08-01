load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/core",
    name = "sb-core",
    config = "CONFIG_SB_CORE",

    srcs = [
        "sb_core.c",
    ],

    hdrs = [
    ],

    conditional_srcs = {
        "CONFIG_SB_PQUEUE":{
            True:[
                "sb_pqueue.c",
            ],
        },
        "CONFIG_SB_NOTIFY":{
            True:[
                "sb_notify.c",
            ],
        },
        "CONFIG_SB_SYSFS":{
            True:[
                "sb_sysfs.c",
            ],
        },
        "CONFIG_SB_VOTE":{
            True:[
                "sb_vote.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],

    qcom_deps = [
    	"drivers/samsung/bsp/sec_class",
    ],

    out = "sb-core.ko",
))
