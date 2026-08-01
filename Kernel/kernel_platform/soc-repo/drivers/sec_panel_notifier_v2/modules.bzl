load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/sec_panel_notifier_v2",
    name = "sec-panel-notifier-v2",
    config = "CONFIG_SEC_PANEL_NOTIFIER_V2",
    srcs = [
        "sec_panel_notifier_v2.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        COMMON_ROOT+":exynos_soc_ddk_header",
        COMMON_ROOT+"/drivers/soc/samsung/exynos/debug:exynos-getcpustate",
        KERNEL_ROOT+":device_ddk_headers",
    ],
    qcom_deps = [
    ],
    out = "sec-panel-notifier-v2.ko",
))
