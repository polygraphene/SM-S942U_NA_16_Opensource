load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/vibrator/common/hqm",
    name = "sec_vib_hqm",
    config = "CONFIG_SEC_VIB_HQM",
    srcs = [
        "sec_vib_hqm.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "sec_vib_hqm.ko",
))
