# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def bsp1_kernel_config(
        perf_config,
        perf_base_kernel,
        perf_kwargs,
        perf_build_img_opts,
        consolidate_config,
        consolidate_base_kernel,
        consolidate_kwargs,
        consolidate_build_img_opts,
        sec_config = None,
        sec_userdebug_config = None,
        sec_eng_config = None,
        sec_factory_config = None,
        sec_prodship_config = None):
    if sec_config == None:
        return {}

    user_config = perf_config | sec_config
    userdebug_config = user_config | sec_userdebug_config
    eng_config = consolidate_config | sec_config | sec_eng_config

    return {
        "user": {
            "config_fragment": user_config,
            "base_kernel": perf_base_kernel,
            "build_img_opts": perf_build_img_opts,
        } | perf_kwargs,
        "userdebug": {
            "config_fragment": userdebug_config,
            "base_kernel": perf_base_kernel,
            "build_img_opts": perf_build_img_opts,
        } | perf_kwargs,
        "eng": {
            "config_fragment": eng_config,
            "base_kernel": consolidate_base_kernel,
            "build_img_opts": consolidate_build_img_opts,
        } | consolidate_kwargs,
        # samsunbg factory variants
        "userfactory": {
            "config_fragment": user_config | sec_factory_config,
            "base_kernel": perf_base_kernel,
            "build_img_opts": perf_build_img_opts,
        } | perf_kwargs,
        "userdebugfactory": {
            "config_fragment": userdebug_config | sec_factory_config,
            "base_kernel": perf_base_kernel,
            "build_img_opts": perf_build_img_opts,
        } | perf_kwargs,
        "engfactory": {
            "config_fragment": eng_config | sec_factory_config,
            "base_kernel": consolidate_base_kernel,
            "build_img_opts": consolidate_build_img_opts,
        } | consolidate_kwargs,
        # samsung productship variangs
        "userprodship": {
            "config_fragment": user_config | sec_prodship_config,
            "base_kernel": perf_base_kernel,
            "build_img_opts": perf_build_img_opts,
        } | perf_kwargs,
    }
