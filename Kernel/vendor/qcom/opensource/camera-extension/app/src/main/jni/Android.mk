LOCAL_PATH:= $(call my-dir)
include $(CLEAR_VARS)
LOCAL_VENDOR_MODULE := true
LOCAL_MODULE    := libjni_fdfeature
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := fdfeature/fdfeature.cpp
LOCAL_C_INCLUDES := \
  fdfeature/aidenoiserengine.h \
  fdfeature/fdfeature.h \
LOCAL_CFLAGS    += -ffast-math -O3 -funroll-loops
LOCAL_HEADER_LIBRARIES := jni_headers
LOCAL_SHARED_LIBRARIES := liblog libqfdservice
LOCAL_USE_VNDK := true
include $(BUILD_SHARED_LIBRARY)