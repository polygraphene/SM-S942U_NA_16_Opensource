load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/kperfmon",
    name = "kperfmon_mod",
    config = "CONFIG_KPERFMON",

    srcs = [
        "kperfmon.c",
        "ologk.c"
    ],

    hdrs = [
        "kperfmon.h",
        "ologk.h",
        "olog.pb.h",
        "perflog.h"
    ],

    slsi_deps = [
        EXTERNAL_MODULE + "/bsp/debug/6.12:sec_debug_mode",
    ],

    qcom_deps = [
        "drivers/samsung/debug/sec_debug",
    ],

    out = "kperfmon_mod.ko",

))