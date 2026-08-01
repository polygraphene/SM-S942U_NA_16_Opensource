load(":ap_module.bzl", "lego_ddk_module", "KERNEL_ROOT", "COMMON_ROOT", "EXTERNAL_MODULE")

cfg = []
cfg.append(lego_ddk_module(
    path = "drivers/sti/abc",
    name = "abc",
    config = "CONFIG_SEC_ABC",
    srcs = [
    ],

    hdrs = [
    ],

    conditional_srcs = {
        "CONFIG_SEC_ABC_COMMON":{
            True:[
                "abc_common.c",
                "abc_spec_manager.c",
            ],
        },
        "CONFIG_SEC_ABC_SPEC_TYPE1":{
            True:[
                "abc_spec_manager_type1.c",
            ],
        },
        "CONFIG_SEC_ABC_MOTTO":{
            True:[
                "abc_motto.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        EXTERNAL_MODULE + "/bsp/class:sec_class",
    ],

    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
    ],

    out = "abc.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/sti/abc",
    name = "abc_hub",
    config = "CONFIG_SEC_ABC_HUB",
    srcs = [
    ],

    hdrs = [
    ],

    conditional_srcs = {
        "CONFIG_SEC_ABC_HUB_CORE":{
            True:[
                "abc_hub_core.c",
            ],
        },
        "CONFIG_SEC_ABC_HUB_BOOTC":{
            True:[
                "abc_hub_bootc.c",
            ],
        },
    },

    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
        EXTERNAL_MODULE + "/bsp/class:sec_class",
        KERNEL_ROOT + "/drivers/sti/abc:abc",
    ],

    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
        "drivers/sti/abc/abc",
    ],

    out = "abc_hub.ko",
))

cfg.append(lego_ddk_module(
    path = "drivers/sti/abc",
    name = "sec_abc_detect_conn",
    config = "CONFIG_SEC_ABC_DETECT_CONN",
    srcs = [
        "connector_setup.c", "connector_state.c", "connector_disconnected_count.c",
    ],
    hdrs = [
    ],
    slsi_deps = [
        KERNEL_ROOT + ":device_ddk_headers",
		KERNEL_ROOT + "/drivers/sti/abc:abc",
        EXTERNAL_MODULE+"/bsp/class:sec_class",
    ],
    qcom_deps = [
        "drivers/samsung/bsp/sec_class",
        "drivers/samsung/bsp/sec_param",
        "drivers/samsung/debug/sec_debug",
		"drivers/sti/abc/abc",
    ],
    out = "sec_abc_detect_conn.ko",
))
