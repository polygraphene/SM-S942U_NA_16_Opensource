load(":kleaf-scripts/modules_register.bzl", "create_module_registry")
load(":modules.bzl", "register_modules")
load(":samsung/bsp1_modules.bzl", "bsp1_create_qualcomm_registry")
load(":samsung/bsp1.bzl", "bsp1_register_modules")
load(":lego_modules.bzl", "get_lego_modules")
load(":ap_module.bzl", "lego_register_modules")


registry = create_module_registry()
register_modules(registry)

_bsp1_registry=bsp1_create_qualcomm_registry(registry)
bsp1_register_modules(_bsp1_registry)

lego_modules = get_lego_modules()
lego_register_modules(registry, lego_modules)
