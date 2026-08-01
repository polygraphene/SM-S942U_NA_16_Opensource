load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []

cfg.append(lego_ddk_module(
    path = "drivers/vibrator/cs/cs40l26/a2h",
    name = "cs40l26_a2h_module",
    config = "CONFIG_SND_SOC_CS40L26",
    srcs = [
        "cs40l26-a2h.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
		KERNEL_ROOT + ":device_ddk_headers",
		KERNEL_ROOT + "/drivers/vibrator/common/inputff:sec_vibrator_inputff_module",
		KERNEL_ROOT + "/drivers/vibrator/common/vib_info:vibrator_info",
        KERNEL_ROOT + "/drivers/firmware/cirrus:cirrus_firmware",
		KERNEL_ROOT + "/drivers/vibrator/cs/cs40l26:vib_cs40l26",
    ],
    qcom_deps = [
		"drivers/vibrator/common/inputff/sec_vibrator_inputff_module",
		"drivers/vibrator/common/vib_info/vibrator_info",
		"drivers/firmware/cirrus/cirrus_firmware",
		"drivers/vibrator/cs/cs40l26/vib_cs40l26",
    ],
    out = "cs40l26_a2h_module.ko",
))
