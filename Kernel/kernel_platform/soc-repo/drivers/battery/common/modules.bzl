load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/battery/common",
    name = "sec-direct-charger",
    config = "CONFIG_DIRECT_CHARGING",

    srcs = [
        "sec_direct_charger.c", "sb_pass_through.c",
    ],

    hdrs = [
        "sec_direct_charger.h",
        "sb_pass_through.h",
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/common:sec-battery",
        KERNEL_ROOT + "/drivers/battery/common:sec-pd",
        KERNEL_ROOT + "/drivers/battery/core:sb-core",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],

    qcom_deps = [
        "drivers/battery/common/sec-battery",
        "drivers/battery/common/sec-pd",
        "drivers/battery/core/sb-core",    
        "drivers/sti/abc/abc",
    ],

    out = "sec-direct-charger.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/battery/common",
    name = "sec-pd",
    config = "CONFIG_SEC_PD",

    srcs = [
        "sec_pd.c", "sec_pd_data.c", "sec_pd_core.c", "sec_pd_async.c",
    ],

    hdrs = [
        "sec_pd.h", "sec_pd_data.h", "sec_pd_core.h",
    ],

    conditional_srcs = {
        "CONFIG_USB_TYPEC_MANAGER_NOTIFIER":{
            True:[
                "sec_pd_event.h", "sec_pd_event.c",
                "sec_pd_sync.c", "sec_pd_wait.c", "sec_pd_mix.c",
            ],
        },
        "CONFIG_ENG_BATTERY_CONCEPT":{
            True:[
                "sec_pd_eng.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/core:sb-core",
        KERNEL_ROOT + "/drivers/usb/typec/manager:usb_typec_manager",
    ],

    qcom_deps = [
        "drivers/battery/core/sb-core",
        "drivers/usb/typec/manager/usb_typec_manager",
    ],

    out = "sec-pd.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/battery/common",
    name = "sb_wireless",
    config = "CONFIG_BATTERY_SAMSUNG",

    srcs = [
        "sb_wireless.c",
    ],

    hdrs = [
    ],

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/core:sb-core",
    ],

    qcom_deps = [
    	"drivers/battery/core/sb-core",
    ],

    out = "sb_wireless.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/battery/common",
    name = "sec-battery",
    config = "CONFIG_BATTERY_SAMSUNG",

    srcs = [
        "sec_charging_modprobe.c", "sec_battery.c", "sec_battery_vote.c", "sec_battery_thermal.c",
        "sec_battery_sysfs.c", "sec_battery_dt.c", "sec_battery_ttf.c", "sec_adc.c", "sec_cisd.c", "sb_full_soc.c", "sb_event.c"
    ],

    hdrs = [
        "sec_charging_modprobe.h",
        "sec_battery.h",
        "sec_battery_vote.h",
        "sec_battery_sysfs.h",
        "sec_battery_dt.h",
        "sec_battery_ttf.h",
        "sec_adc.h",
        "sec_cisd.h",
        "sb_full_soc.h",
        "sb_event.h",
        "sb_checklist_app.h",
        "battery_logger.h",
        "sec_charging_common.h",
    ],

    conditional_srcs = {
        "CONFIG_ENG_BATTERY_CONCEPT":{
            True:[
                "sb_checklist_app.c",
            ],
        },
        "CONFIG_STEP_CHARGING":{
            True:[
                "sec_step_charging.c",
            ],
        },
        "CONFIG_WIRELESS_AUTH":{
            True:[
                "sec_battery_misc.c",
            ],
        },
        "CONFIG_WIRELESS_CHARGING":{
            True:[
                "sec_battery_wc.c",
            ],
        },
        "CONFIG_WIRELESS_TX_MODE":{
            True:[
                "sb_tx.c",
                "sb_tx.h",
            ],
        },
        "CONFIG_HALL_NOTIFIER":{
            True:[
                "sb_mag.c",
                "sb_mag.h",
            ],
        },
        "CONFIG_BATTERY_LOGGING":{
            True:[
                "battery_logger.c",
                "sb_batt_dump.c",
                "sb_batt_dump.h",
            ],
        },
        "CONFIG_SEC_HEATMAP_LOGGING":{
            True:[
                "sec_hmap_logging.c",
                "sec_hmap_logging.h",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        KERNEL_ROOT + "/drivers/battery/common:sec-pd",
        KERNEL_ROOT + "/drivers/battery/core:sb-core",
        KERNEL_ROOT + "/drivers/battery/module/dt_mod:sb-dt-mod",
        KERNEL_ROOT + "/drivers/muic/common:common_muic",
        KERNEL_ROOT + "/drivers/usb/common/vbus_notifier:vbus_notifier",
        KERNEL_ROOT + "/drivers/usb/typec/manager:usb_typec_manager",
        KERNEL_ROOT + "/drivers/input/misc/hall:hall_ic_notifier_module",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],

    qcom_deps = [
        "drivers/battery/common/sec-pd",
        "drivers/battery/core/sb-core",
        "drivers/battery/module/dt_mod/sb-dt-mod",
        "drivers/muic/common/common_muic",
        "drivers/usb/common/vbus_notifier/vbus_notifier",
        "drivers/usb/typec/manager/usb_typec_manager",
        "drivers/input/misc/hall/hall_ic_notifier_module",
        "drivers/sti/abc/abc",
    ],

    out = "sec-battery.ko",
))
