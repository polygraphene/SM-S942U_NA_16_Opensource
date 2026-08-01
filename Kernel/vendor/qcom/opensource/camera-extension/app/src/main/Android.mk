DISABLE_SDCAM_EXTEN := false
ifeq ($(TARGET_USES_QMAA),true)
  ifneq ($(TARGET_USES_QMAA_OVERRIDE_CAMERA), true)
    DISABLE_SDCAM_EXTEN := true
  endif
endif
ifeq ($(DISABLE_SDCAM_EXTEN),false)
  ifneq ($(strip $(SOONG_CONFIG_qticamera_apk)),true)
    LOCAL_PATH:= $(call my-dir)
    include $(CLEAR_VARS)
    LOCAL_MODULE_TAGS := optional
    LOCAL_STATIC_JAVA_LIBRARIES += android-support-v7-recyclerview
    LOCAL_SRC_FILES := $(call all-java-files-under)
    LOCAL_RESOURCE_DIR += $(LOCAL_PATH)/res
    LOCAL_PACKAGE_NAME := CamExtension
    LOCAL_VENDOR_MODULE := true
    LOCAL_PRIVILEGED_MODULE := true
    LOCAL_SDK_VERSION := current
    LOCAL_RENDERSCRIPT_TARGET_API := 23
    LOCAL_JNI_SHARED_LIBRARIES := libjni_fdfeature
    include $(BUILD_PACKAGE)
    include $(call all-makefiles-under, $(LOCAL_PATH))
  endif
endif
