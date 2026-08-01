LOCAL_PATH := $(call my-dir)

ifneq ($(TARGET_DISABLE_PAL_ST),true)

include $(CLEAR_VARS)

LOCAL_MODULE := libstreamsensorpcmdata_headers
LOCAL_EXPORT_C_INCLUDE_DIRS := $(LOCAL_PATH)/inc

include $(CLEAR_VARS)

LOCAL_MODULE_TAGS := optional
LOCAL_MODULE := libstream_sensorpcmdata
LOCAL_MODULE_OWNER := qti
LOCAL_VENDOR_MODULE := true

LOCAL_CPPFLAGS += -fexceptions -frtti

# add for gcov dump
ifeq ($(AUDIO_FEATURE_ENABLED_GCOV), true)
LOCAL_CFLAGS += -g --coverage -fprofile-arcs -ftest-coverage
LOCAL_CPPFLAGS += -g --coverage -fprofile-arcs -ftest-coverage
LOCAL_LDFLAGS += -g --coverage -fprofile-arcs -ftest-coverage
endif

LOCAL_SRC_FILES := \
	src/StreamSensorPCMData.cpp \

LOCAL_C_INCLUDES += \
    $(LOCAL_PATH)/inc

LOCAL_C_INCLUDES += $(TOP)/system/media/audio_route/include \
					$(TOP)/vendor/qcom/proprietary/args/gsl/api
# { SEC_AUDIO_COMMON
LOCAL_C_INCLUDES += $(TOP)/system/media/audio/include

SEC_AUDIO_VARS := vendor/samsung/variant/audio/sec_audioreach_vars.mk
include $(SEC_AUDIO_VARS)
# } SEC_AUDIO_COMMON

LOCAL_HEADER_LIBRARIES := \
	libstream_sensorpcmdata_headers \
    libstream_common_headers \
    libarpal_headers \
    libspf-headers \
    libvui_dmgr_headers \
    libarvui_intf_headers \
    libaudiofeaturestats_headers \
    liblisten_headers \
    libacdb_headers \
    libaudioroute \
    libarpal_internalheaders \
    libarmemlog_headers


LOCAL_SHARED_LIBRARIES := \
    liblog \
    libcutils \
    liblx-osal \
    libar-pal \
    libexpat \
	libstream_common

# { SEC_AUDIO_COMMON
LOCAL_SHARED_LIBRARIES += libutils
# } SEC_AUDIO_COMMON

ifeq ($(USE_PAL_STATIC_LINKING_MODULES),true)
    include $(BUILD_STATIC_LIBRARY)
else
    include $(BUILD_SHARED_LIBRARY)
endif

endif
