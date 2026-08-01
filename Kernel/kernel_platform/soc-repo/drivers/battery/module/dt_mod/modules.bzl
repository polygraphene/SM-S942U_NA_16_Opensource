load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/module/dt_mod",
    name = "sb-dt-mod",
    config = "CONFIG_SB_DT_MOD",

    srcs = [

    ],

    hdrs = [
        "sb_dt_mod_log.h",
        "sb_dt_mod_data.h", "sb_dt_mod_of.h",
        "sb_dt_mod_fw.h", "sb_dt_mod_update.h",
        "sb_dt_mod_sysfs.h",
    ],

    conditional_srcs = {
        "CONFIG_ENG_BATTERY_CONCEPT":{
            True:[
                "sb_dt_mod_data.c", "sb_dt_mod_of.c",
                "sb_dt_mod_fw.c", "sb_dt_mod_update.c",
                "sb_dt_mod_sysfs.c",
                "sb_dt_mod.c",
            ],
            False:[
                "sb_dt_mod_dummy.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],

    qcom_deps = [
    	"drivers/samsung/bsp/sec_class",
    ],

    out = "sb-dt-mod.ko",
))
