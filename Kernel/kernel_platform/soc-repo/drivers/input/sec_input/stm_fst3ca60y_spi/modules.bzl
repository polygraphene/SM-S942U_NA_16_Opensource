load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/input/sec_input/stm_fst3ca60y_spi",
    name = "fst3ca60y_spi",
    config = "CONFIG_TOUCHSCREEN_STM_FST3CA60Y_SPI",
    srcs = [
        "stm_cmd.c", "stm_core.c", "stm_dump.c",
        "stm_fn.c", "stm_fw.c", "stm_spi.c",
    ],

    hdrs = [
        "stm_dev.h",
        "stm_reg.h",
    ],

    conditional_srcs = {
        "CONFIG_SAMSUNG_PRODUCT_SHIP":{
            False:[
                "stm_vendor.c",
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

    out = "fst3ca60y_spi.ko",
))
