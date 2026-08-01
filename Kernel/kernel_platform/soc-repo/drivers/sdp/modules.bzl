load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/sdp",
    name = "sdp",
    config = "CONFIG_SDP",
    srcs = [
        "adaptive_mipi_v2.c",
        "sdp_debug.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT+":device_ddk_headers",
        KERNEL_ROOT+"/drivers/misc/drb:drb",
    ],
    qcom_deps = [
        "drivers/misc/drb/drb",
    ],
    out = "sdp.ko",
))
