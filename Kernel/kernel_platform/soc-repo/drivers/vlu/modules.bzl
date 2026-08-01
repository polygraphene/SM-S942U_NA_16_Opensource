def register_modules(registry):
    registry.register(
        name = "drivers/vlu/vlu",
        out = "vlu.ko",
        config = "CONFIG_VLU",
        srcs = [
            # do not sort
            "drivers/vlu/device.c",
            "drivers/vlu/fs.c",
            "drivers/vlu/manager.c",
            "drivers/vlu/vlu.h",
            "drivers/vlu/vlu_private.h",
        ] + [
            "drivers/ufs/host/ufs-sec-feature.h"
        ],
        conditional_srcs = {
            "CONFIG_SYSFS": {
                True: [
                    # do not sort
                    "drivers/vlu/sysfs.c",
                ],
            },
            "CONFIG_VLU_DEVICE_MOCK_TEST": {
                True: [
                    # do not sort
                    "drivers/vlu/mock_bdev.c",
                ],
            },
            "CONFIG_VLU_FAULT_INJECTION": {
                True: [
                    # do not sort
                    "drivers/vlu/fault_inject.c",
                ],
            },
            "CONFIG_VLU_ERROR_RECORD": {
                True: [
                    # do not sort
                    "drivers/vlu/error_record.c",
                ]
            },
        },
        deps = [
            # do not sort
            "drivers/ufs/host/ufs_sec",
            "drivers/samsung/debug/sec_debug",
        ],
    )
