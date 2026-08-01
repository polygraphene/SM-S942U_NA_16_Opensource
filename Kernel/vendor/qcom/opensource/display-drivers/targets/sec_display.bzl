load("//soc-repo:configs/oem/lego_config.bzl", "lego_config")

# the function will be added by panel driver
# this file must be copied first before the panel drivers
get_configs_functions = list()
get_config_srcs_functions = list()
get_config_deps_functions = list()

log_prefix = '[DISPLAY-DRIVER] '

def get_config_options():
    config_options = list()

    for get_configs in get_configs_functions:
        config_options = config_options + get_configs()

    # get unique config_option
    #config_options = list(set(config_options))

    return config_options

def define_sec_display():
    config_options = get_config_options()
    
    for config_option in config_options:
        print(log_prefix + 'Enable : ' + config_option + ' by display driver')

    return config_options

def sec_display_config_srcs():
    config_srcs = dict()

    for config_srcs_function in get_config_srcs_functions:
        config_srcs.update(config_srcs_function())

    return config_srcs

def sec_display_config_deps():
    config_deps = dict()

    for config_deps_function in get_config_deps_functions:
        config_deps.update(config_deps_function())

    return config_deps

def get_configs_lego():
    config_options = [
        # Empty List
    ]
    
    display_driver_config_options = [
        "CONFIG_SEC_PANEL_NOTIFIER_V2",
        "CONFIG_SEC_DEBUG",
        "CONFIG_INPUT_SEC_NOTIFIER",
        "CONFIG_DEV_RIL_BRIDGE",
        "CONFIG_SDP",
        "CONFIG_SEC_ABC",
    ]

    lego_configs = list(lego_config.keys())

    for config_option in display_driver_config_options:
        config_status = 'Not Defined'
        if config_option in lego_configs:
            config_status = 'Enable'
            config_options.append(config_option)

        print(log_prefix + config_status + ' : ' + config_option + ' by lego_config')

    print(log_prefix + ' get_configs_lego')

    return config_options

get_configs_functions.append(get_configs_lego)

# location of "display_driver_config_options"
#  - bazel_common device : //KERNEL/LEGO/DEVICE/display/qc_B/bazel_common/sec_display.bzl
#  - display_driver_config_options : defined in the sec_display.bzl of bazel_common device
def get_configs_M1_S6E3FAE_AMS627LW01_VHM():
    config_options = [
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_PANEL_M1_S6E3FAE_AMS627LW01_VHM_FHD",
    ]

    print(log_prefix + ' get_configs_M1_S6E3FAE_AMS627LW01_VHM()')

    return config_options

get_configs_functions.append(get_configs_M1_S6E3FAE_AMS627LW01_VHM)

def get_config_srcs_M1_S6E3FAE_AMS627LW01_VHM():
    config_srcs = {
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_PANEL_M1_S6E3FAE_AMS627LW01_VHM_FHD": [
            "msm/samsung/M1_S6E3FAE_AMS627LW01_VHM/M1_S6E3FAE_AMS627LW01_VHM_panel.c",
        ],
    }

    print(log_prefix + ' get_config_srcs_M1_S6E3FAE_AMS627LW01_VHM()')

    return config_srcs

get_config_srcs_functions.append(get_config_srcs_M1_S6E3FAE_AMS627LW01_VHM)

# location of "display_driver_config_options"
#  - bazel_common device : //KERNEL/LEGO/DEVICE/display/qc_B/bazel_common/sec_display.bzl
#  - display_driver_config_options : defined in the sec_display.bzl of bazel_common device
def get_configs_M1_S6E3FAE_AMS627LW01():
    config_options = [
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_PANEL_M1_S6E3FAE_AMS627LW01_FHD",
    ]

    print(log_prefix + ' get_configs_M1_S6E3FAE_AMS627LW01()')

    return config_options

get_configs_functions.append(get_configs_M1_S6E3FAE_AMS627LW01)

def get_config_srcs_M1_S6E3FAE_AMS627LW01():
    config_srcs = {
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_PANEL_M1_S6E3FAE_AMS627LW01_FHD" : [
            "msm/samsung/M1_S6E3FAE_AMS627LW01/M1_S6E3FAE_AMS627LW01_panel.c",
        ],
    }

    print(log_prefix + ' get_config_srcs_M1_S6E3FAE_AMS627LW01()')

    return config_srcs

get_config_srcs_functions.append(get_config_srcs_M1_S6E3FAE_AMS627LW01)

# location of "display_driver_config_options"
#  - bazel_common device : //KERNEL/LEGO/DEVICE/display/qc_B/bazel_common/sec_display.bzl
#  - display_driver_config_options : defined in the sec_display.bzl of bazel_common device
def get_configs_panel_common():
    config_options = [
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_DISPLAY_SAMSUNG",
        "CONFIG_SEC_DEBUG",
    ]

    print(log_prefix + ' get_configs_panel_common()')

    return config_options

get_configs_functions.append(get_configs_panel_common)

def get_config_srcs_common():
    config_srcs = {
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_DISPLAY_SAMSUNG" : [
            "msm/samsung/PBA_BOOTING/ss_dsi_panel_PBA_BOOTING_fhd.c",
            "msm/samsung/ss_dsi_panel_sysfs.c",
            "msm/samsung/ss_dsi_panel_debug.c",
            "msm/samsung/ss_dsi_panel_common.c",
            "msm/samsung/ss_dsi_mdnie_lite_common.c",
            "msm/samsung/ss_dpui_common.c",
            "msm/samsung/ss_copr_common.c",
            "msm/samsung/ss_wrapper_common.c",
            "msm/samsung/ss_panel_parse.c",
            "msm/samsung/ss_panel_power.c",
            "msm/samsung/SELF_DISPLAY/self_display.c",
            "msm/samsung/MAFPC/ss_dsi_mafpc.c",
        ],
        "CONFIG_PANEL_MAX77816_I2C" : [
            "msm/samsung/PMIC/ss_boost_max77816_i2c.c",
        ],
        "CONFIG_PANEL_PBA_FHD_DSI1" : [
            "msm/samsung/PBA_BOOTING_DSI1/ss_dsi_panel_PBA_BOOTING_fhd_dsi1.c",
        ],
    }

    print(log_prefix + ' get_config_srcs_common()')

    return config_srcs

get_config_srcs_functions.append(get_config_srcs_common)

def get_config_deps_common():
    config_deps = {
        # key value must be added to "display_driver_config_options" of the bazel_common device
        "CONFIG_SEC_DEBUG" : [
            "//soc-repo:%b/drivers/samsung/debug/sec_debug",
        ],
        "CONFIG_SDP" : [
            "//soc-repo:%b/drivers/sdp/sdp",
        ],
        "CONFIG_SEC_PANEL_NOTIFIER_V2" : [
            "//soc-repo:%b/drivers/sec_panel_notifier_v2/sec-panel-notifier-v2",
        ],
        "CONFIG_INPUT_SEC_NOTIFIER" : [
            "//soc-repo:%b/drivers/input/sec_input/sec_input_notifier",
        ],
        "CONFIG_DEV_RIL_BRIDGE" : [
            "//soc-repo:%b/drivers/misc/drb/drb",
        ],
        "CONFIG_SEC_ABC" : [
            "//soc-repo:%b/drivers/sti/abc/abc",
        ],
    }

    print(log_prefix + ' get_config_deps_common()')

    return config_deps

get_config_deps_functions.append(get_config_deps_common)
