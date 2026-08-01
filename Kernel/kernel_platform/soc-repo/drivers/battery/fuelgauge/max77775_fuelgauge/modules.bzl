load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/fuelgauge/max77775_fuelgauge",
    name = "max77775-fuelgauge",
    config = "CONFIG_FUELGAUGE_MAX77775",

    srcs = [
        "max77775_fuelgauge.c",
    ],

    hdrs = [
        "max77775_fuelgauge.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/common:sec-battery",
        KERNEL_ROOT + "/drivers/mfd/maxim:mfd_max77775",
    ],

    qcom_deps = [
    	"drivers/battery/common/sec-battery",
    	"drivers/mfd/maxim/mfd_max77775",
    ],

    out = "max77775-fuelgauge.ko",
))
