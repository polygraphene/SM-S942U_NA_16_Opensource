load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/vibrator/common/inputff",
    name = "sec_vibrator_inputff_module",
    config = "CONFIG_SEC_VIBRATOR_INPUTFF",
    srcs = [
        "sec_vibrator_inputff.c",
		"sec_vibrator_inputff_sysfs.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
		KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],
    qcom_deps = [
		"drivers/usb/notify/usb_notify_layer",
        "drivers/sti/abc/abc",
    ],
    out = "sec_vibrator_inputff_module.ko",
))
