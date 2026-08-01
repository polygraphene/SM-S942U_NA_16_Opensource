def register_modules(registry):
    registry.register(
        name = "drivers/sensors/sensors_core",
        out = "sensors_core.ko",
        config = "CONFIG_SENSORS",
        srcs = [
            # do not sort
            "drivers/sensors/sensors_core.c",
        ],
    )
