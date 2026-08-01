load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/mfd/maxim",
    name = "mfd_max77775",
    config = "CONFIG_MFD_MAX77775",
    srcs = [
        "max77775.c",
		"max77775-irq.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/usb/typec/common:pdic_notifier_module",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],
    qcom_deps = [
	    "drivers/usb/notify/usb_notify_layer",
		"drivers/usb/typec/common/pdic_notifier_module",
		"drivers/usb/typec/manager/if_cb_manager",
		"drivers/sti/abc/abc",
    ],
    out = "mfd_max77775.ko",
))
