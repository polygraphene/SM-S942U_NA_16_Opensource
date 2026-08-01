obj-${CONFIG_SB_DT_MOD}	+= sb-dt-mod.o

ifneq ($(filter y m, $(CONFIG_ENG_BATTERY_CONCEPT)),)
sb-dt-mod-${CONFIG_SB_DT_MOD} := sb_dt_mod_data.o sb_dt_mod_of.o \
				sb_dt_mod_fw.o sb_dt_mod_update.o \
				sb_dt_mod_sysfs.o \
				sb_dt_mod.o
else
sb-dt-mod-${CONFIG_SB_DT_MOD} := sb_dt_mod_dummy.o
endif

ccflags-y := -Wformat
