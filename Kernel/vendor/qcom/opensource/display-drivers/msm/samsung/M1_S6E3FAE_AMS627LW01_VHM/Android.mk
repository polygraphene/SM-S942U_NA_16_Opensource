XXD := /usr/bin/xxd
SED := /bin/sed

#Translate .dat file to .h to cover the case which can not use request_firmware(Recovery Mode)
CLEAR_TMP := $(shell rm -f M1_S6E3FAE_AMS627LW01_VHM_PDF_DATA)
CLEAR_CURRENT := $(shell rm -f $(DISPLAY_BLD_DIR)/msm/samsung/M1_S6E3FAE_AMS627LW01_VHM/M1_S6E3FAE_AMS627LW01_VHM_PDF.h)
COPY_TO_HERE := $(shell cp -vf $(DISPLAY_BLD_DIR)/msm/samsung/panel_data_file/M1_S6E3FAE_AMS627LW01_VHM.dat M1_S6E3FAE_AMS627LW01_VHM_PDF_DATA)
DATA_TO_HEX := $(shell $(XXD) -i M1_S6E3FAE_AMS627LW01_VHM_PDF_DATA > $(DISPLAY_BLD_DIR)/msm/samsung/M1_S6E3FAE_AMS627LW01_VHM/M1_S6E3FAE_AMS627LW01_VHM_PDF.h)
ADD_NULL_CHR := $(shell $(SED) -i -e 's/\([0-9a-f]\)$$/\0, 0x00/' $(DISPLAY_BLD_DIR)/msm/samsung/M1_S6E3FAE_AMS627LW01_VHM/M1_S6E3FAE_AMS627LW01_VHM_PDF.h)
