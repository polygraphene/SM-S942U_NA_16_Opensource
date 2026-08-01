load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/staging/android/switch",
    name = "sec_switch_class",
    config = "CONFIG_ANDROID_SWITCH",
    srcs = [
        "switch_class.c",
    ],
    hdrs = [
	],
    slsi_deps = [
		"//common:all_headers_aarch64",
		KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "sec_switch_class.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/staging/android/switch",
    name = "sec_switch_gpio",
    config = "CONFIG_ANDROID_SWITCH_GPIO",
    srcs = [
        "switch_gpio.c",
    ],
    hdrs = [
	],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "sec_switch_gpio.ko",
))
