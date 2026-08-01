# SPDX-License-Identifier: GPL-2.0
# COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.

def bsp1_create_qualcomm_registry(
        qcom_registry):
    cfg = struct(
        arch = "arm64",
        vendor = "qcom",
        qcom_registry = qcom_registry,
    )

    def register(
            arch_supported,
            vendor_supported,
            name,
            srcs,
            out,
            config = None,
            conditional_srcs = None,
            includes = None,
            deps = None,
            deps_qemu = None,
            deps_qualcomm = None,
            **kwargs):
        deps_merged = []

        if "all" not in arch_supported and cfg.arch not in arch_supported:
            return

        if "all" not in vendor_supported and cfg.vendor not in vendor_supported:
            return

        if deps:
            deps_merged.extend(deps)

        if deps_qualcomm:
            deps_merged.extend(deps_qualcomm)

        cfg.qcom_registry.register(
            name = name,
            srcs = srcs,
            out = out,
            config = config,
            conditional_srcs = conditional_srcs,
            deps = deps_merged,
            includes = includes,
            **kwargs
        )

    return struct(
        register = register,
    )
