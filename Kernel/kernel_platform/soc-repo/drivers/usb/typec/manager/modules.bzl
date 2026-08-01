load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/usb/typec/manager",
    name = "usb_typec_manager",
    config = "CONFIG_USB_TYPEC_MANAGER_NOTIFIER",
    srcs = [
        "usb_typec_manager_notifier.c",
    ],
    hdrs = [
    ],
    conditional_srcs = {
        "CONFIG_USB_HW_PARAM":{
            True:[
                "usb_typec_manager_hwparam.c",
            ],
        },
    },
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/usb/typec/common:pdic_notifier_module",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
        KERNEL_ROOT + "/drivers/usb/common/vbus_notifier:vbus_notifier",
        KERNEL_ROOT + "/drivers/muic/common:common_muic",
		EXTERNAL_MODULE+"/bsp/class:sec_class",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],
    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
        "drivers/usb/typec/common/pdic_notifier_module",
		"drivers/usb/notify/usb_notifier",
		"drivers/usb/notify/usb_notify_layer",
		"drivers/usb/common/vbus_notifier/vbus_notifier",
		"drivers/muic/common/common_muic",
        "drivers/staging/android/switch/sec_switch_class",
        "drivers/sti/abc/abc",
    ],
    out = "usb_typec_manager.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/usb/typec/manager",
    name = "if_cb_manager",
    config = "CONFIG_IF_CB_MANAGER",
    srcs = [
        "if_cb_manager.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "if_cb_manager.ko",
))
