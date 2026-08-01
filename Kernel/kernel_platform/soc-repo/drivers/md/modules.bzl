def register_modules(registry):
    registry.register(
        name = "drivers/md/dm-verity-debug",
        out = "dm-verity-debug.ko",
        config = "CONFIG_DM_VERITY_DEBUG",
        srcs = [
                    "drivers/md/dm-verity-debug.c",
                    "drivers/md/dm-verity-debug.h",
        ],
    )

    registry.register(
        name = "drivers/md/alta_bigdata",
        out = "alta_bigdata.ko",
        config = "CONFIG_DM_ALTA_BIGDATA",
        srcs = [
                    "drivers/md/alta_bigdata.c",
                    "drivers/md/dm-verity-debug.h",
        ],
        deps = [
                    # do not sort
                    "drivers/md/dm-verity-debug",
        ],
    )