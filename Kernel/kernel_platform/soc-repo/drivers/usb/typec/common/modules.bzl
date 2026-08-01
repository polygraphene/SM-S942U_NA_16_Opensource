load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/usb/typec/common",
    name = "pdic_notifier_module",
    config = "CONFIG_PDIC_NOTIFIER",
    srcs = [
        "pdic_notifier.c",
		"pdic_sysfs.c",
		"pdic_core.c",
		"pdic_misc.c",
		"pdic_param.c",
    ],
    hdrs = [
    ],
    conditional_srcs = {
        "CONFIG_PDIC_POLICY":{
            True:[
                "pdic_policy.c",
            ],
        },
    },
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
		KERNEL_ROOT + "/drivers/staging/android/switch:sec_switch_class",
		EXTERNAL_MODULE+"/bsp/class:sec_class",
    ],
    qcom_deps = [
	    "drivers/samsung/bsp/sec_class",
		"drivers/usb/notify/usb_notify_layer",
		"drivers/usb/common/vbus_notifier/vbus_notifier",
        "drivers/staging/android/switch/sec_switch_class",
    ],
    out = "pdic_notifier_module.ko",
))
