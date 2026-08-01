load(":mm/sec_mm/modules.bzl", register_sec_mm = "register_modules")

def register_modules(registry):
    register_sec_mm(registry)
    registry.register(
        name = "mm/zsmalloc",
        out = "zsmalloc.ko",
        config = "CONFIG_ZSMALLOC",
        srcs = [
            # do not sort
            "mm/zsmalloc.c",
        ],
    )
