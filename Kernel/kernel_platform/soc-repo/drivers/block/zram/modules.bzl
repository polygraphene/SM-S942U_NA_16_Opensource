def register_modules(registry):
    registry.register(
        name = "drivers/block/zram/zram",
        out = "zram.ko",
        config = "CONFIG_ZRAM",
        srcs = [
            # do not sort
            "drivers/block/zram/zcomp.c",
            "drivers/block/zram/zram_drv.c",
            "drivers/block/zram/zcomp.h",
            "drivers/block/zram/zram_drv.h",
            "drivers/soc/qcom/qpace/qpace.h",
        ],
        conditional_srcs = {
            "CONFIG_ZRAM_EXT": {
                True: [
                    "drivers/block/zram/madvise.c",
                    "drivers/block/zram/zram_ext.c",
                    "drivers/block/zram/zram_ext.h",
                ],
            },
            "CONFIG_ZRAM_VLU": {
                True: [
                    "drivers/block/zram/zram_vlu.c",
                    "drivers/block/zram/zram_vlu.h",
                    "drivers/vlu/vlu.h",
                ],
            },
        },
        deps = [
            # do not sort
            "drivers/samsung/debug/sec_debug",
            "drivers/soc/qcom/qpace/qpace_drv",
            "mm/sec_mm/sec_mm",
            "mm/zsmalloc",
            "drivers/vlu/vlu",
        ],
    )
