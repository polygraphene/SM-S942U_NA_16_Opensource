load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/input/misc/hall/haechitech",
    name = "haechitech",
    config = "CONFIG_INPUT_DIGITAL_HALL_HAECHITECH",
    srcs = [
        "haechitech.c",
    ],

    hdrs = [
        "haechitech.h",
    ],

    conditional_srcs = {
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        "//exynos/external-modules/bsp/class:sec_class",
        KERNEL_ROOT + "/drivers/input/sec_input:sec_common_fn",
		KERNEL_ROOT + "/drivers/input/misc/hall:hall_ic_notifier_module",
    ],

    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
        "drivers/input/sec_input/sec_common_fn",
		"drivers/input/misc/hall/hall_ic_notifier_module",
    ],

    out = "haechitech.ko",
))

