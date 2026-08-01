load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")
cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/knox/kzt",
    name = "kzt",
    config = "CONFIG_KZT",
    srcs = [                               
        "kzt_common.h",
        "kzt_ioctl.c",
        "kzt_main.c",
        "kzt_main.h",
        "kzt_offset.c"
    ],
    hdrs = [
    ],
    conditional_srcs = {
    },
    slsi_deps = [
    ],
    out = "kzt.ko",  
                          
))