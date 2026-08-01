load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/usb/notify",
    name = "usb_vendor_hook_receiver",
    config = "CONFIG_USB_VENDOR_HOOK_RECEIVER",
    srcs = [
        "usb_vendor_hook_receiver.c",
    ],
    hdrs = [
        "usb_vendor_hook_receiver.h",
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
    ],
    qcom_deps = [
		"drivers/usb/notify/usb_notify_layer",
    ],
    out = "usb_vendor_hook_receiver.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/usb/notify",
    name = "usb_notify_layer",
    config = "CONFIG_USB_NOTIFY_LAYER",
    srcs = [
        "usb_notify.c",
		"usb_notify_sysfs.c",
		"dock_notify.c",
        "dock_notify.h",
		"usblog_proc_notify.c",
    ],
    hdrs = [
		"usb_notify_sysfs.h",
		"dock_notify.h",
		"host_notify_class.h",
	],
    conditional_srcs = {
        "CONFIG_USB_HOST_NOTIFY":{
            True:[
                "host_notify_class.c",
            ],
        },
		"CONFIG_USB_EXTERNAL_NOTIFY":{
            True:[
                "external_notify.c",
            ],
        },
		"CONFIG_USB_NOTIFY_PROC_LOG":{
            True:[
                "usblog_proc_notify.c",
            ],
        },
    },
    slsi_deps = [
		"//common:all_headers_aarch64",
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "usb_notify_layer.ko",
))
cfg.append(lego_ddk_module(
    path = "drivers/usb/notify",
    name = "usb_notifier_module",
    config = "CONFIG_USB_NOTIFIER",
    srcs = [
        "usb_notifier.c",
    ],
    hdrs = [
		"usb_notifier.h",
	],
    slsi_deps = [
		"//common:all_headers_aarch64",
		KERNEL_ROOT + ":device_ddk_headers",
		KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
		KERNEL_ROOT + "/drivers/usb/typec/manager:usb_typec_manager",
		KERNEL_ROOT + "/drivers/muic/common:common_muic",
		KERNEL_ROOT + "/drivers/usb/common/vbus_notifier:vbus_notifier",
		COMMON_ROOT + "/drivers/usb/dwc3:dwc3-exynos-usb",
		COMMON_ROOT + "/drivers/phy/samsung/usb:phy-exynos-usbdrd-super",

    ],
    qcom_deps = [
        "drivers/usb/notify/usb_notifier",
        "drivers/usb/notify/usb_notify_layer",
        "drivers/usb/typec/common/pdic_notifier_module",
        "drivers/usb/typec/maxim/pdic_max77775",
		"drivers/usb/common/vbus_notifier/vbus_notifier",
		"drivers/usb/typec/manager/usb_typec_manager",
		"drivers/muic/common/common_muic",
		"drivers/usb/dwc3/dwc3-msm",
    ],
    out = "usb_notifier_module.ko",
))

