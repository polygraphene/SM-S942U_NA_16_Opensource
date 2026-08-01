ifneq ($(wildcard $(QCPATH)/bluetooth),)
include $(QCPATH)/bluetooth/build/bt-vendor-product.mk
endif
ifeq ($(TARGET_USES_QTI_UWB), true)
ifneq ($(wildcard $(QCPATH)/uwb),)
include $(QCPATH)/uwb/build/uwb-vendor-product.mk
endif
endif
include vendor/qcom/opensource/bt-kernel/bt_kernel_vendor_board.mk
ifeq ($(TARGET_USES_QMAA_OVERRIDE_BLUETOOTH), true)
.PHONY: btfm_tp btfm_tp_package btfm_tp_dlkm
btfm_tp: btfm_tp_package btfm_tp_dlkm
btfm_tp_dlkm: $(BT_KERNEL_DRIVER)
ifeq ($(TARGET_USES_QTI_UWB), true)
btfm_tp_package: $(BTFM_PACKAGES) $(BTFM_PACKAGES_DEBUG) $(UWB_PACKAGES) $(UWB_PACKAGES_DEBUG)
else
btfm_tp_package: $(BTFM_PACKAGES) $(BTFM_PACKAGES_DEBUG)
endif
$(warning "BTFM Techpack configuration = $(btfm_tp_package)")
else
.PHONY: btfm_tp
btfm_tp:
endif
