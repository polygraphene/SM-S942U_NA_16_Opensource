load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/firmware/cirrus",
    name = "cirrus_firmware",
    config = "CONFIG_CIRRUS_FIRMWARE_CL_DSP",
    srcs = [
        "cl_dsp.c",
		"cl_dsp-debugfs.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "cirrus_firmware.ko",
))
