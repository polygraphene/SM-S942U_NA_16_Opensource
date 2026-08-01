// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung Specific feature
 *
 * Copyright (C) 2025 Samsung Electronics Co., Ltd.
 *
 * Authors:
 *	Storage Driver <storage.sec@samsung.com>
 */

#ifndef __UFS_SEC_FEATURE_H__
#define __UFS_SEC_FEATURE_H__

#include "drivers/ufs/core/ufshcd-priv.h"

#include <ufs/ufshci.h>

#define UFS_UN_20_DIGITS 20
#define UFS_UN_MAX_DIGITS (UFS_UN_20_DIGITS + 1)

#define SERIAL_NUM_SIZE 7

#define SCSI_UFS_TIMEOUT (10 * HZ)

#define UFS_S_INFO_SIZE 512
#define UFS_SHI_SIZE 256

#define HEALTH_DESC_PARAM_SEC_FLT 0x22
#define HEALTH_DESC_PARAM_KIC_FLT 0x11
#define HEALTH_DESC_PARAM_MIC_FLT 0x5
#define HEALTH_DESC_PARAM_SKH_FLT 0x5

#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
/* for UFS phy tune nodes */

/*
 * base address and size of ufsphy_mem are needed to check.
 */
#define UFS_SEC_PHY_BASE 0x1d80000
#define UFS_SEC_PHY_COM_SIZE 0x2000

#define UFS_SEC_MAX_TUNING 20

struct sec_phy_tuning_entry {
	u32 device_id;
	u32 reg_offset;
	u32 tuning_val;
	int entry_cnt;
};

struct ufs_sec_phy_tuning {
	u32 count;
	struct sec_phy_tuning_entry *entries;
};

struct sec_phy_value_entry {
	u32 reg_offset;
	u32 val;
};

struct ufs_sec_phy_value {
	u32 count;
	struct sec_phy_value_entry *entries;
};
#endif

struct ufs_vendor_dev_info {
	struct ufs_hba *hba;
	char unique_number[UFS_UN_MAX_DIGITS];
	u8 lt;
	u16 flt;
	u8 eli;
	unsigned int ic;
	char s_info[UFS_S_INFO_SIZE];
	char shi[UFS_SHI_SIZE];
	bool device_stuck;
	bool skip_flush;
	bool hist_on;
#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
	struct ufs_sec_phy_tuning *sec_ptt;
	struct ufs_sec_phy_value *sec_pv;
#endif
};

/* SEC next WB : begin */
enum ufs_sec_wb_state {
	WB_OFF = 0,
	WB_ON
};

struct ufs_sec_wb_info {
	bool support;
	u64 state_ts;
	u64 enable_ms;
	u64 disable_ms;
	u64 amount_kb;
	u64 enable_cnt;
	u64 disable_cnt;
	u64 err_cnt;
};
/* SEC next WB : end */

/* vendor specific flag_idn */
enum {
	QUERY_FLAG_IDN_SEC_HCGC_ANALYSYS = 0x13,
	QUERY_FLAG_IDN_SEC_HCGC_EXECUTE = 0x14,
	QUERY_FLAG_IDN_SEC_VLU_EN = 0xFE
};

/* vendor specific attr_idn */
enum {
	QUERY_ATTR_IDN_SEC_VLU_WRITE_COUNT = 0xDC,
	QUERY_ATTR_IDN_SEC_CUR_OP_REGION0_LEN = 0xE4,
	QUERY_ATTR_IDN_SEC_CUR_OP_REGION1_LEN = 0xE8,
	QUERY_ATTR_IDN_SEC_OPER_REGION_BOUNDARY = 0xEC,
	QUERY_ATTR_IDN_SEC_HCGC_STATE = 0xF0,	// bHCGCState, bHCGCProgressStatus
	QUERY_ATTR_IDN_SEC_HCGC_SIZE = 0xFA,  // wHCGCSize
	QUERY_ATTR_IDN_SEC_HCGC_AVAIL_SIZE = 0xFC,  // wHCGCAvailSize, bHCGCFreeBlockMaxSize
	QUERY_ATTR_IDN_SEC_HCGC_RATIO = 0xFE,  // bHCGCRatio, bHCGCFreeBlockLevel
	QUERY_ATTR_IDN_SEC_HCGC_OPERATION = 0xFF, // wHCGCOperation
};

/* vendor specific desc_idn */
enum {
	QUERY_DESC_IDN_VENDOR_DEVICE = 0xF0,
	QUERY_DESC_IDN_VENDOR_GEOMETRY = 0xF7
};

/* vendor specific device_desc_param */
enum {
	DEVICE_DESC_PARAM_VENDOR_FEA_SUP = 0xFB
};

/* vendor specific geometry_desc_param */
enum {
	GEOMETRY_DESC_PARAM_VS_VLU_MAX_ALLOC_UNITS = 0xFB
};

/* Possible values for dExtendedUFSFeaturesSupport */
enum {
	UFS_SEC_EXT_HCGC_SUPPORT = BIT(10),
};

/* Possible values for dVendorSpecificFeaturesSupport */
enum {
	UFS_VENDOR_DEV_HCGC = BIT(0),
	UFS_VENDOR_DEV_STREAMID = BIT(4),
	UFS_VENDOR_DEV_PSA = BIT(5),
	UFS_VENDOR_DEV_VLU = BIT(6),
};

/* UFS SEC HCGC : begin */
enum ufs_sec_hcgc_op {
	HCGC_OP_nop = 0,
	HCGC_OP_stop,
	HCGC_OP_analyze,
	HCGC_OP_execute,
	HCGC_OP_max,
};

enum ufs_sec_hcgc_status {
	HCGC_STATE_need_to_analyze = 0,
	HCGC_STATE_analyzing,
	HCGC_STATE_need_to_execute,
	HCGC_STATE_executing,
	HCGC_STATE_done,
	HCGC_STATE_max,
};

struct ufs_sec_hcgc_info {
	bool support;		/* UFS : feature support */
	bool allow;		/* Host : feature allow */
	int disable_threshold_lt;	/* LT threshold that HCGC is not allowed */

	u32 bHCGCState;
	u32 wHCGCAvailSize;
	u32 wHCGCSize;
	u32 bHCGCRatio;
	u32 bHCGCOperation;

	atomic_t hcgc_op_cnt[HCGC_OP_max];	/* HCGC op count */
	atomic_t hcgc_op_err_cnt[HCGC_OP_max];	/* HCGC op error count */
};
/* UFS SEC HCGC : end */

/* SEC VLU : begin */
#define UFS_SEC_VLU_MAX_LUN			8
#define UFS_SEC_VLU_MEMTYPE			0xFF
#define UFS_SEC_VLU_IOCTL_QUERY			0x53FF

/**
 * struct ufs_sec_vlu_query_data
 * @opcode: type of data to query (descriptor/attribute/flag)
 * @idn: id of the data structure
 * @buf_size: number of allocated bytes/data size on return
 * @buffer: data location
 *
 * Received: buffer and buf_size (available space for transferred data)
 * Submitted: opcode, idn, length, buf_size
 */
struct ufs_sec_vlu_query_data {
	u32 opcode;
	u8 idn;
	u16 buf_size;
	u8 buffer[0];
};

struct ufs_sec_vlu_info {
	bool allow;		/* Host : feature allow */
	bool support;		/* UFS : feature support */
	bool provisioned;	/* provisioned for VLU */
	bool enabled;		/* en/disable VLU */
	u32 disable_threshold_lt;	/* LT threshold that VLU is not allowed */
};
/* SEC VLU : end */

/* SEC cmd log : begin */
struct ufs_sec_cmd_info {
	u8 opcode;
	u32 lba;
	int transfer_len;
	u8 lun;
};

enum ufs_sec_log_str_t {
	UFS_SEC_CMD_SEND,
	UFS_SEC_CMD_COMP,
	UFS_SEC_QUERY_SEND,
	UFS_SEC_QUERY_COMP,
	UFS_SEC_NOP_SEND,
	UFS_SEC_NOP_COMP,
	UFS_SEC_TM_SEND,
	UFS_SEC_TM_COMP,
	UFS_SEC_TM_ERR,
	UFS_SEC_UIC_SEND,
	UFS_SEC_UIC_COMP,
};

static const char * const ufs_sec_log_str[] = {
	[UFS_SEC_CMD_SEND] = "scsi_send",
	[UFS_SEC_CMD_COMP] = "scsi_cmpl",
	[UFS_SEC_QUERY_SEND] = "query_send",
	[UFS_SEC_QUERY_COMP] = "query_cmpl",
	[UFS_SEC_NOP_SEND] = "nop_send",
	[UFS_SEC_NOP_COMP] = "nop_cmpl",
	[UFS_SEC_TM_SEND] = "tm_send",
	[UFS_SEC_TM_COMP] = "tm_cmpl",
	[UFS_SEC_TM_ERR] = "tm_err",
	[UFS_SEC_UIC_SEND] = "uic_send",
	[UFS_SEC_UIC_COMP] = "uic_cmpl",
};

struct ufs_sec_cmd_log_entry {
	const char *str;	/* ufs_sec_log_str */
	u8 lun;
	u8 cmd_id;
	u32 lba;
	int transfer_len;
	u8 idn;		/* used only for query idn */
	unsigned long outstanding_reqs;
	unsigned int tag;
	u64 tstamp;
};

#define UFS_SEC_CMD_LOGGING_MAX 200
#define UFS_SEC_CMD_LOGNODE_MAX 64
struct ufs_sec_cmd_log_info {
	struct ufs_sec_cmd_log_entry *entries;
	int pos;
};
/* SEC cmd log : end */

struct ufs_sec_feature_info {
	struct device *dev;
	struct ufs_vendor_dev_info *vdi;

	struct ufs_sec_wb_info *ufs_wb;
	struct ufs_sec_wb_info *ufs_wb_backup;

	struct ufs_sec_hcgc_info *ufs_hcgc;
	struct ufs_sec_vlu_info *ufs_vlu;

	struct ufs_sec_err_info *ufs_err;
	struct ufs_sec_err_info *ufs_err_backup;
	struct ufs_sec_err_info *ufs_err_hist;

	struct ufs_sec_cmd_log_info *ufs_cmd_log;

	struct notifier_block reboot_notify;
	struct delayed_work noti_work;

	u32 ext_ufs_feature_sup;
	u32 vendor_spec_feature_sup;

	u32 last_ucmd;
	bool ucmd_complete;

	enum query_opcode last_qcmd;
	enum dev_cmd_type qcmd_type;
	bool qcmd_complete;
};

/* call by vendor module */
void ufs_sec_init_logging(void);
void ufs_sec_adjust_caps_quirks(struct ufs_hba *hba);
void ufs_sec_config_features(struct ufs_hba *hba);
void ufs_sec_set_features(struct ufs_hba *hba);
void ufs_sec_remove_features(struct ufs_hba *hba);
void ufs_sec_register_vendor_hooks(void);

bool ufs_sec_is_flush_needed(void);
void ufs_sec_set_skip_flush(bool set);
void ufs_sec_check_device_stuck(void);

void ufs_sec_inc_hwrst_cnt(void);
void ufs_sec_inc_op_err(struct ufs_hba *hba, enum ufs_event_type evt, void *data);
void ufs_sec_print_err(bool forced_print);

/* SEC next WB */
bool ufs_sec_is_wb_supported(void);
int ufs_sec_wb_ctrl(bool enable);
void ufs_sec_wb_register_reset_notify(void *func);

/* SEC HCGC */
bool ufs_sec_is_hcgc_allowed(void);
int ufs_sec_hcgc_query_attr(struct ufs_hba *hba,
		enum query_opcode opcode, enum attr_idn idn, u32 *val);
int ufs_sec_stop_hcgc_operation(struct ufs_hba *hba);

/* SEC VLU */
int ufs_sec_vlu_ctrl(struct request_queue *queue, void *vlu_data);

/* internal use */
void ufs_sec_get_health_desc(struct ufs_hba *hba);
void ufs_sec_get_vendor_spec_feature(struct ufs_hba *hba);
bool ufs_sec_check_vendor_spec_feature(u32 mask);

inline bool ufs_sec_is_err_cnt_allowed(void);

#endif
