def register_modules(register):
    register.register(
        name = "mm/sec_mm/sec_mm",
        out = "sec_mm.ko",
        config = "CONFIG_SEC_MM",
        srcs = [
		        "mm/sec_mm/dump_tasks.c",
		        "mm/sec_mm/lowfile_detect.c",
		        "mm/sec_mm/panic_handler.c",
		        "mm/sec_mm/sec_mm_debug.c",
		        "mm/sec_mm/sec_mm_init.c",
		        "mm/sec_mm/sec_mm_sysfs.c",
		        "mm/sec_mm/sec_mm_trace.c",
		        "mm/sec_mm/sec_mm_tune.c",
        ],
        deps = [
			"drivers/dma-buf/heaps/qcom_dma_heaps",
        ],
    )

    register.register(
        name = "mm/sec_mm/hpp",
        out = "hpp.ko",
        config = "CONFIG_HUGEPAGE_POOL",
        srcs = [
            "mm/sec_mm/hpp.c",
            "mm/sec_mm/hpp_trace.c",
        ],
        deps = [
            "mm/sec_mm/sec_mm",
        ],
    )
