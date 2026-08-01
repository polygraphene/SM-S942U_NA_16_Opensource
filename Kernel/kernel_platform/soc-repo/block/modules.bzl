def register_modules(registry):
    registry.register(
        name = "block/blk-sec-common",
        out = "blk-sec-common.ko",
        config = "CONFIG_BLK_SEC_COMMON",
        srcs = [
            # do not sort
            "block/blk-sec-common.c",
            "block/blk-sec.h",
        ] + [
            "drivers/ufs/host/ufs-sec-feature.h",
        ],
        deps = [
            # do not sort
            "drivers/samsung/bsp/sec_class",
            "drivers/ufs/host/ufs_sec",
        ],
    )

    registry.register(
        name = "block/blk-sec-stats",
        out = "blk-sec-stats.ko",
        config = "CONFIG_BLK_SEC_STATS",
        srcs = [
            # do not sort
            "block/blk-sec-stat.c",
            "block/blk-sec-stat-pio.c",
            "block/blk-sec-stat-traffic.c",
            "block/blk-sec.h",
        ] + [
            "drivers/ufs/host/ufs-sec-feature.h",
        ],
        deps = [
            # do not sort
            "block/blk-sec-common",
            "drivers/ufs/host/ufs_sec",
            "drivers/samsung/bsp/sec_class",
        ],
    )

    registry.register(
        name = "block/blk-sec-wb",
        out = "blk-sec-wb.ko",
        config = "CONFIG_BLK_SEC_WB",
        srcs = [
            # do not sort
            "block/blk-sec.h",
            "block/blk-sec-wb.c",
        ] + [
            "drivers/ufs/host/ufs-sec-feature.h",
        ],
        deps = [
            # do not sort
            "block/blk-sec-common",
            "drivers/ufs/host/ufs_sec",
            "drivers/samsung/bsp/sec_class",
        ],
    )

    registry.register(
        name = "block/ssg",
        out = "ssg.ko",
        config = "CONFIG_MQ_IOSCHED_SSG",
        srcs = [
            # do not sort
            "block/ssg-cgroup.c",
            "block/ssg-iosched.c",
            "block/ssg-stat.c",
            "block/ssg-wb.c",
            "block/ssg.h",
            "block/blk-sec.h",
        ],
        deps = [
            # do not sort
	    "block/blk-sec-common",
            "block/blk-sec-stats",
            "block/blk-sec-wb",
	    "drivers/ufs/host/ufs_sec",
            "drivers/samsung/bsp/sec_class",
        ],
    )
