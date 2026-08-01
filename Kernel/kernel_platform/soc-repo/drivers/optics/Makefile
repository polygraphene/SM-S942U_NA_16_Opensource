KBUILD_CFLAGS += -Wno-unused-variable -Wno-unused-function -Wno-unused-label -Wno-unused-parameter -Wno-frame-larger-than= -Wno-vla -Wno-uninitialized

obj-$(CONFIG_SENSORS_FLICKER_SELF_TEST) += flicker_test.o

KBUILD_CFLAGS += -Wno-unused-variable -Wno-unused-function -Wno-unused-label -Wno-unused-parameter -Wno-frame-larger-than= -Wno-vla -Wno-uninitialized -Wno-incompatible-function-pointer-types

stk_qc-y += stk6dax.o stk6dax_fifo.o stk6dax_sec.o common_i2c.o common_timer.o common_gpio_sec.o
stk_qc-$(CONFIG_FLICKER_ANTI_ALIASING) += flicker_anti_aliasing.o
stk_qc-$(CONFIG_FLICKER_ANTI_ALIASING) += fft.o
ifeq ($(CONFIG_FLICKER_ANTI_ALIASING),)
stk_qc-y += fft.o
endif # ifeq ($(CONFIG_FLICKER_ANTI_ALIASING),)
stk_qc-$(CONFIG_FLICKER_CLOCK_HELPER) += flicker_clock_helper.o

obj-$(CONFIG_SENSORS_STK6DAX) += stk_qc.o