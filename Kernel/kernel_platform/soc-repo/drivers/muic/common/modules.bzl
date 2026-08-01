load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/muic/common",
    name = "common_muic",
    srcs = [
        "muic-core.c",
		"muic_notifier.c",
		"muic_param.c",
    ],
    hdrs = [
    ],
    config = "CONFIG_USE_MUIC",
    conditional_srcs = {
        "CONFIG_MUIC_COMMON_SYSFS":{
            True:[
                "muic_sysfs.c",
            ],
        },
    },
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/usb/notify:usb_notify_layer",
        KERNEL_ROOT + "/drivers/staging/android/switch:sec_switch_class",
        KERNEL_ROOT + "/drivers/usb/typec/manager:if_cb_manager",
        EXTERNAL_MODULE+"/bsp/class:sec_class", 
    ],
    qcom_deps = [
	    "drivers/samsung/bsp/sec_class",
        "drivers/mfd/maxim/max77775_log.h",
		"drivers/mfd/maxim/max77775-private.h",
		"drivers/mfd/maxim/max77775.h",
		"drivers/usb/notify/usb_notify_layer",
        "drivers/staging/android/switch/sec_switch_class",
    ],
    out = "common_muic.ko",
))