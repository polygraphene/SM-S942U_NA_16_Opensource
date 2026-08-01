load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
flicker_deps = []
cfg.append(lego_ddk_module(
    path = "drivers/optics",
    name = "flicker_test",
    config = "CONFIG_SENSORS_FLICKER_SELF_TEST",
    srcs = [
        "flicker_test.c"
    ],
    hdrs = [
        "flicker_test.h"
    ],
    qcom_deps = [
        "drivers/leds/flash/leds-qcom-flash",
        "drivers/leds/leds_s2mpb02/leds-s2mpb02_mod",
    ],
    out = "flicker_test.ko",
    copts = [
        "-Wno-unused-variable",
        "-Wno-unused-function",
        "-Wno-unused-label",
        "-Wno-unused-parameter"
    ]
))

flicker_deps.append("drivers/optics/flicker_test")

cfg.append(lego_ddk_module(
    path = "drivers/optics",
    name = "stk_qc",
    config = "CONFIG_SENSORS_STK6DAX",
    srcs = [
        "common_define.h",
        "platform_config.h",
        "stk6dax_sec.h",
        "stk6dax_ver.h",
        "common_gpio_sec.c",
        "common_i2c.c",
        "common_timer.c",
        "stk6dax_fifo.c",
        "stk6dax_sec.c",
        "stk6dax.c",
        "stk6dax.h"
    ],
    conditional_srcs = {
        "CONFIG_FLICKER_ANTI_ALIASING": {
            True:[
                "flicker_anti_aliasing.c",
                "flicker_anti_aliasing.h",
                "fft.c"
            ],
            False:[
                "fft.c"
            ]
        }
    },
    hdrs = [],
    qcom_deps = [
		"drivers/sensors/sensors_core",
    ] + flicker_deps,
    out = "stk_qc.ko",
    copts = [
        "-Wno-unused-variable",
        "-Wno-unused-function",
        "-Wno-unused-label",
        "-Wno-unused-parameter"
    ]
))
