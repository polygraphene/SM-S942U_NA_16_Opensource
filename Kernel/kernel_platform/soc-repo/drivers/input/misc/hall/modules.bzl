load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/input/misc/hall",
    name = "hall_ic",
    config = "CONFIG_INPUT_HALL_IC",
    srcs = [
        "hall_ic.c",
    ],

    hdrs = [
    ],

    conditional_srcs = {
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        EXTERNAL_MODULE+"/bsp/class:sec_class",
        KERNEL_ROOT + "/drivers/input/sec_input:sec_common_fn",
        KERNEL_ROOT + "/drivers/input/misc/hall:hall_ic_notifier_module",
    ],

    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
		"drivers/input/sec_input/sec_common_fn",
		"drivers/input/misc/hall/hall_ic_notifier_module",
    ],

    out = "hall_ic.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/input/misc/hall",
    name = "hall_ic_notifier_module",
    config = "CONFIG_HALL_NOTIFIER",
    srcs = [
        "hall_ic_notifier.c",
    ],

    hdrs = [
    ],

    conditional_srcs = {
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],

    qcom_deps = [
    ],

    out = "hall_ic_notifier_module.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/input/misc/hall",
    name = "sec_hall_dumpkey_module",
    config = "CONFIG_HALL_DUMP_KEY_MODE",
    srcs = [
        "sec_hall_dumpkey.c",
    ],

    hdrs = [
    ],

    conditional_srcs = {
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
    ],

    qcom_deps = [
    ],

    out = "sec_hall_dumpkey_module.ko",
))
