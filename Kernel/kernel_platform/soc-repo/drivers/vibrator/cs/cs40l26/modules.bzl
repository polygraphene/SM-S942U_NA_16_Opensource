load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/vibrator/cs/cs40l26",
    name = "vib_cs40l26",
    config = "CONFIG_INPUT_CS40L26_I2C",
    srcs = [
		"cs40l26.c",
		"cs40l26-tables.c",
		"cs40l26-sysfs.c",
		"cs40l26-i2c.c",
		"cs40l26-debugfs.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/vibrator/common/inputff:sec_vibrator_inputff_module",
		KERNEL_ROOT + "/drivers/vibrator/common/vib_info:vibrator_info",
		KERNEL_ROOT + "/drivers/vibrator/common/hqm:sec_vib_hqm",
        KERNEL_ROOT + "/drivers/firmware/cirrus:cirrus_firmware",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],
    qcom_deps = [
	    "drivers/vibrator/common/inputff/sec_vibrator_inputff_module",
		"drivers/vibrator/common/vib_info/vibrator_info",
		"drivers/vibrator/common/hqm/sec_vib_hqm",
		"drivers/firmware/cirrus/cirrus_firmware",
        "drivers/sti/abc/abc",
    ],
    out = "vib_cs40l26.ko",
))

