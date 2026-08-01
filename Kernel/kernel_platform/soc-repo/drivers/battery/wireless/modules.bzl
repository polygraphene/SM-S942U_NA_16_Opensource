load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/wireless",
    name = "s2miw06-charger",
    config = "CONFIG_WIRELESS_CHARGER_S2MIW06",

    srcs = [
        "s2miw06_charger.c", "s2miw06_fod.c", "s2miw06_cmfet.c", "s2miw06_min_duty.c",
    ],

    hdrs = [
        "s2miw06_charger.h",
        "s2miw06_fod.h",
        "s2miw06_cmfet.h",
        "s2miw06_min_duty.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/common:sb_wireless",
        KERNEL_ROOT + "/drivers/battery/common:sec-battery",
    ],

    qcom_deps = [
        "drivers/battery/common/sb_wireless",
        "drivers/battery/common/sec-battery",
    ],

    out = "s2miw06-charger.ko",
))
