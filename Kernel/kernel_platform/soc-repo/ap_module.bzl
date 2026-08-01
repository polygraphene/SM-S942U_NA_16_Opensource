KERNEL_ROOT = ""
COMMON_ROOT = ""
EXTERNAL_MODULE = ""

def add_dev_path(srcs, dev_path):
    if not srcs:
        return {}
    for config, values in srcs.items():
        if True in values:
            srcs[config][True] = [dev_path + "/" + file for file in values[True]]
        if False in values:
            srcs[config][False] = [dev_path + "/" + file for file in values[False]]
    return srcs

def lego_ddk_module(path, name, srcs, out, config, includes=[], hdrs=None, conditional_srcs=None, slsi_deps=None, qcom_deps=None, copts=[]):
    return struct (
        name = path+ "/" + name,
        config = config,
        srcs = [ path + "/" + f for f in srcs ],
        hdrs = [ path + "/" + f for f in hdrs ],
        includes = [ path + "/" + f for f in includes ],
        conditional_srcs = add_dev_path(conditional_srcs, path),
        deps = qcom_deps,
        out = out,
        copts = copts,
    )

def lego_register_modules(registry, lego_modules):
    for lego_cfg in lego_modules:
        registry.register(
            name = lego_cfg.name,
            config = lego_cfg.config,
            srcs = lego_cfg.srcs,
            hdrs = lego_cfg.hdrs,
            conditional_srcs = lego_cfg.conditional_srcs,
            includes = lego_cfg.includes,
            deps = lego_cfg.deps,
            out = lego_cfg.out,
            copts = lego_cfg.copts,
        )

