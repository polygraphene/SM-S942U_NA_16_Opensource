def register_modules(registry):
    registry.register(
        name = "drivers/rtc/rtc-pm8xxx",
        out = "rtc-pm8xxx.ko",
        config = "CONFIG_RTC_DRV_PM8XXX",
        srcs = [
            # do not sort
            "drivers/rtc/rtc-pm8xxx.c",
        ],
    )

    registry.register(
        name = "drivers/rtc/sec_pon_alarm",
        out = "sec_pon_alarm.ko",
        config = "CONFIG_RTC_AUTO_PWRON",
        srcs = [
            # do not sort
            "drivers/rtc/sec_pon_alarm.c",
        ],
        deps = [
            # do not sort
            "drivers/rtc/rtc-pm8xxx",
            "drivers/samsung/bsp/sec_param",
        ],
    )