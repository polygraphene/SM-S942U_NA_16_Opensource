ccflags-y += -I$(srctree)/techpack/audio/asoc/codecs/uda20/inc/
ccflags-y += -I$(srctree)/sound/soc/codecs/tas25xx_driver/inc/
ccflags-y += -I$(srctree)/sound/soc/mediatek/common/
ccflags-y += -I$(src)

obj-$(CONFIG_SND_SOC_TAS25XX) += snd-soc-tas25xx.o

snd-soc-tas25xx-$(CONFIG_SND_SOC_TAS25XX) := src/tas25xx-codec.o \
	src/tas25xx-regmap.o \
	src/tas25xx.o \
	src/tas25xx-logic.o \
	src/tas25xx-regbin-parser.o

ifneq ($(CONFIG_TAS25XX_MISC),)
snd-soc-tas25xx-objs += src/tas25xx-misc.o
endif

