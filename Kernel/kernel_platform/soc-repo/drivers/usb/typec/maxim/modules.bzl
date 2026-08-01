load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/usb/typec/maxim",
    name = "pdic_max77775",
    config = "CONFIG_CCIC_MAX77775",
    srcs = [
        "max77775_cc.c",
		"max77775_pd.c",
		"max77775_usbc.c",
		"max77775_alternate.c",
    ],
    hdrs = [
    ],
    conditional_srcs = {
        "CONFIG_MUIC_MAX77775":{
            True:[
                "max77775-muic.c",
				"max77775-muic-ccic.c",
            ],
        },
		"CONFIG_HV_MUIC_MAX77775_AFC":{
            True:[
                "max77775-muic-afc.c",
            ],
        },
    },
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/usb/typec/common:pdic_notifier_module",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
        KERNEL_ROOT + "/drivers/usb/common/vbus_notifier:vbus_notifier",
        KERNEL_ROOT + "/drivers/mfd/maxim:mfd_max77775",
        KERNEL_ROOT + "/drivers/usb/typec/manager:usb_typec_manager",
        KERNEL_ROOT + "/drivers/usb/typec/manager:if_cb_manager",
        KERNEL_ROOT + "/drivers/muic/common:common_muic",
        KERNEL_ROOT + "/drivers/battery/common:sec-pd",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],
    qcom_deps = [
        "drivers/mfd/maxim/mfd_max77775",
		"drivers/usb/typec/common/pdic_notifier_module",
		"drivers/usb/notify/usb_notify_layer",
		"drivers/usb/typec/manager/if_cb_manager",
		"drivers/muic/common/common_muic",
		"drivers/usb/common/vbus_notifier/vbus_notifier",
		"drivers/usb/typec/manager/usb_typec_manager",
		"drivers/battery/common/sec-pd",
        "drivers/sti/abc/abc",
    ],
    out = "pdic_max77775.ko",
))
