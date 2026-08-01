load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/input/sec_input/synaptics_s3916t",
    name = "synaptics_s3916t_spi",
    config = "CONFIG_TOUCHSCREEN_SYNAPTICS_S3916T_SPI",
    srcs = [
        "synaptics_spi.c", "synaptics_core.c", "synaptics_interrupt.c",
        "synaptics_fn.c", "synaptics_fw.c", "synaptics_dump.c",
        "synaptics_cmd.c", "synaptics_ic_setting.c",
    ],

    hdrs = [
        "synaptics_base.h",
        "synaptics_dev.h",
        "synaptics_reg.h",
    ],

    conditional_srcs = {
        "CONFIG_SAMSUNG_PRODUCT_SHIP":{
            False:[
                "synaptics_vendor.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        EXTERNAL_MODULE+"/bsp/class:sec_class",
        KERNEL_ROOT + "/drivers/input/sec_input:sec_common_fn",
        KERNEL_ROOT + "/drivers/input/sec_input:sec_input_notifier",
		KERNEL_ROOT + "/drivers/gpu/drm/samsung/panel:mcd-panel",
		KERNEL_ROOT + "/drivers/sec_panel_notifier_v2:sec-panel-notifier-v2",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
        KERNEL_ROOT + "/drivers/tee/tui:tuihw-inf",
        "//exynos/soc-series/common/drivers/spi:spi_s3c64xx.ext.dev",
    ],

    qcom_deps = [
        "drivers/input/sec_input/sec_common_fn",
        "drivers/input/sec_input/sec_input_notifier",
        "drivers/sec_panel_notifier_v2/sec-panel-notifier-v2",
        "drivers/sti/abc/abc",
    ],

    out = "synaptics_s3916t_spi.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/input/sec_input/synaptics_s3916t",
    name = "synaptics_s3916t_i2c",
    config = "CONFIG_TOUCHSCREEN_SYNAPTICS_S3916T_I2C",
    srcs = [
        "synaptics_i2c.c", "synaptics_core.c", "synaptics_interrupt.c",
        "synaptics_fn.c", "synaptics_fw.c", "synaptics_dump.c",
        "synaptics_cmd.c", "synaptics_ic_setting.c",
    ],

    hdrs = [
        "synaptics_base.h",
        "synaptics_dev.h",
        "synaptics_reg.h",
    ],

    conditional_srcs = {
        "CONFIG_SAMSUNG_PRODUCT_SHIP":{
            False:[
                "synaptics_vendor.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        EXTERNAL_MODULE+"/bsp/class:sec_class",
        KERNEL_ROOT + "/drivers/input/sec_input:sec_common_fn",
        KERNEL_ROOT + "/drivers/input/sec_input:sec_input_notifier",
        KERNEL_ROOT + "/drivers/gpu/drm/samsung/panel:mcd-panel",
        KERNEL_ROOT + "/drivers/sec_panel_notifier_v2:sec-panel-notifier-v2",
        KERNEL_ROOT + "/drivers/tee/tui:tuihw-inf",
    ],

    qcom_deps = [
        "drivers/input/sec_input/sec_common_fn",
        "drivers/input/sec_input/sec_input_notifier",
        "drivers/sec_panel_notifier_v2/sec-panel-notifier-v2",
    ],

    out = "synaptics_s3916t_i2c.ko",
))
