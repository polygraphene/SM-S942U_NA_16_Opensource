// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung Specific feature : sysfs-nodes
 *
 * Copyright (C) 2025 Samsung Electronics Co., Ltd.
 *
 * Authors:
 *	Storage Driver <storage.sec@samsung.com>
 */

#include "ufs-sec-sysfs.h"

#include <linux/sysfs.h>
#include <linux/blk-pm.h>
#include <linux/blkdev.h>
#include <linux/sbitmap.h>
#include <scsi/scsi_device.h>
#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
#include <linux/phy/phy.h>
#include <linux/phy/phy-qcom-ufs.h>

#include "ufs-qcom.h"
#endif

/* sec specific vendor sysfs nodes */
struct device *sec_ufs_node_dev;
#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
struct device *sec_ufs_phy_tune_dev;
#endif

/* UFS info nodes : begin */
static ssize_t ufs_sec_unique_number_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%s\n", get_vdi_member(unique_number));
}
static DEVICE_ATTR(un, 0440, ufs_sec_unique_number_show, NULL);

static ssize_t ufs_sec_lt_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);

	if (!hba) {
		dev_err(dev, "skipping ufs lt read\n");
		set_vdi_member(lt, 0);
	} else if (hba->ufshcd_state == UFSHCD_STATE_OPERATIONAL) {
		ufshcd_rpm_get_sync(hba);
		ufs_sec_get_health_desc(hba);
		ufshcd_rpm_put(hba);
	} else {
		/* return previous LT value if not operational */
		dev_info(dev, "ufshcd_state: %d, old LT: %01x\n",
				hba->ufshcd_state, get_vdi_member(lt));
	}

	return snprintf(buf, PAGE_SIZE, "%01x\n", get_vdi_member(lt));
}
static DEVICE_ATTR(lt, 0444, ufs_sec_lt_show, NULL);

static ssize_t ufs_sec_flt_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);

	if (!hba) {
		dev_err(dev, "skipping ufs flt read\n");
		set_vdi_member(flt, 0);
	} else if (hba->ufshcd_state == UFSHCD_STATE_OPERATIONAL) {
		ufshcd_rpm_get_sync(hba);
		ufs_sec_get_health_desc(hba);
		ufshcd_rpm_put(hba);
	} else {
		/* return previous FLT value if not operational */
		dev_info(dev, "ufshcd_state : %d, old FLT: %u\n",
				hba->ufshcd_state, get_vdi_member(flt));
	}

	return snprintf(buf, PAGE_SIZE, "%u\n", get_vdi_member(flt));
}
static DEVICE_ATTR(flt, 0444, ufs_sec_flt_show, NULL);

static ssize_t ufs_sec_eli_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);

	if (!hba) {
		dev_err(dev, "skipping ufs eli read\n");
		set_vdi_member(eli, 0);
	} else if (hba->ufshcd_state == UFSHCD_STATE_OPERATIONAL) {
		ufshcd_rpm_get_sync(hba);
		ufs_sec_get_health_desc(hba);
		ufshcd_rpm_put(hba);
	} else {
		/* return previous ELI value if not operational */
		dev_info(dev, "ufshcd_state: %d, old eli: %01x\n",
				hba->ufshcd_state, get_vdi_member(eli));
	}

	return sprintf(buf, "%u\n", get_vdi_member(eli));
}
static DEVICE_ATTR(eli, 0444, ufs_sec_eli_show, NULL);

static ssize_t ufs_sec_ic_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%u\n", get_vdi_member(ic));
}

static ssize_t ufs_sec_ic_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned int value;

	if (kstrtou32(buf, 0, &value))
		return -EINVAL;

	set_vdi_member(ic, value);

	return count;
}
static DEVICE_ATTR(ic, 0664, ufs_sec_ic_show, ufs_sec_ic_store);

static ssize_t ufs_sec_shi_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%s\n", get_vdi_member(shi));
}

static ssize_t ufs_sec_shi_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	char shi_buf[UFS_SHI_SIZE] = {0, };

	if (sscanf(buf, "%255[^\n]%*c", shi_buf) != 1)
		return -EINVAL;

	snprintf(get_vdi_member(shi), UFS_SHI_SIZE, "%s", shi_buf);

	return count;
}
static DEVICE_ATTR(shi, 0664, ufs_sec_shi_show, ufs_sec_shi_store);

static ssize_t ufs_sec_hist_info_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	return SEC_UFS_ERR_HIST_SUM(buf);
}

static bool is_valid_hist_info(const char *buf,
		struct ufs_sec_err_hist_cnt *errinfo)
{
	int ret;

	ret = sscanf(buf, UFS_ERR_FORMAT,
			&errinfo->utp_err,
			&errinfo->uic_err,
			&errinfo->hw_reset_err,
			&errinfo->link_startup_err,
			&errinfo->link_lost_err,
			&errinfo->utmr_query_err,
			&errinfo->read_err,
			&errinfo->write_err,
			&errinfo->device_fatal_err,
			&errinfo->medium_err,
			&errinfo->hardware_err,
			&errinfo->illegal_req,
			&errinfo->data_prot,
			&errinfo->others,
			&errinfo->hibern_err);

	if (ret != UFS_ERR_NUM)
		return false;

	return true;
}

static ssize_t ufs_sec_hist_info_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_sec_err_hist_cnt errinfo = {};

	if (!is_valid_hist_info(buf, &errinfo)) {
		dev_err(dev, "%s: invalid error value(%s)\n", __func__, buf);
		return -EINVAL;
	}

	if (!get_vdi_member(hist_on))
		set_vdi_member(hist_on, true);

	SEC_UFS_ERR_INFO_HIST_SET_VALUE(UTP_cnt, UTP_err, errinfo.utp_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(UIC_err_cnt, UIC_err, errinfo.uic_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(op_cnt, HW_RESET_cnt, errinfo.hw_reset_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(op_cnt, link_startup_cnt, errinfo.link_startup_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(Fatal_err_cnt, LLE, errinfo.link_lost_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(UTP_cnt, UTMR_query_task_cnt, errinfo.utmr_query_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(UTP_cnt, UTR_read_err, errinfo.read_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(UTP_cnt, UTR_write_err, errinfo.write_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(Fatal_err_cnt, DFE, errinfo.device_fatal_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(sense_cnt, scsi_medium_err, errinfo.medium_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(sense_cnt, scsi_hw_err, errinfo.hardware_err);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(sense_cnt, scsi_illegal_req, errinfo.illegal_req);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(sense_cnt, scsi_data_prot, errinfo.data_prot);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(sense_cnt, scsi_others, errinfo.others);
	SEC_UFS_ERR_INFO_HIST_SET_VALUE(op_cnt, HB_hist_cnt, errinfo.hibern_err);

	return count;
}
static DEVICE_ATTR(hist, 0664, ufs_sec_hist_info_show, ufs_sec_hist_info_store);

static ssize_t ufs_sec_man_id_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);

	if (!hba) {
		dev_err(dev, "skipping ufs manid read\n");
		return -EINVAL;
	}

	return snprintf(buf, PAGE_SIZE, "%04x\n", hba->dev_info.wmanufacturerid);
}
static DEVICE_ATTR(man_id, 0444, ufs_sec_man_id_show, NULL);

static bool ufs_sec_wait_for_clear_pending(struct ufs_hba *hba, u64 timeout_us)
{
	struct scsi_device *sdp;
	unsigned long flags;
	unsigned int tm_pending = 0;
	unsigned int tr_pending = 0;
	bool timeout = true;
	ktime_t start;

	ufshcd_hold(hba);

	start = ktime_get();

	do {
		spin_lock_irqsave(hba->host->host_lock, flags);

		tr_pending = 0;

		tm_pending = ufshcd_readl(hba, REG_UTP_TASK_REQ_DOOR_BELL);
		__shost_for_each_device(sdp, hba->host)
			tr_pending += sbitmap_weight(&sdp->budget_map);

		spin_unlock_irqrestore(hba->host->host_lock, flags);

		if (!tm_pending && !tr_pending) {
			timeout = false;
			break;
		}

		usleep_range(5000, 5100);
	} while (ktime_to_us(ktime_sub(ktime_get(), start)) < timeout_us);

	ufshcd_release(hba);

	return timeout;
}

static int ufs_sec_send_pon(struct ufs_hba *hba)
{
	struct scsi_device *sdp = hba->ufs_device_wlun;
	const unsigned char cdb[6] = { START_STOP, 0, 0, 0, UFS_POWERDOWN_PWR_MODE << 4, 0 };
	struct scsi_sense_hdr sshdr;
	const struct scsi_exec_args args = {
		.sshdr = &sshdr,
		.req_flags = BLK_MQ_REQ_PM,
		.scmd_flags = SCMD_FAIL_IF_RECOVERING,
	};
	int retries;
	int ret;

	for (retries = 3; retries > 0; --retries) {
		ret = scsi_execute_cmd(sdp, cdb, REQ_OP_DRV_IN, NULL,
				0, 10 * HZ, 0, &args);
		if (ret <= 0)
			break;
	}

	if (ret) {
		if (ret > 0) {
			if (scsi_sense_valid(&sshdr))
				scsi_print_sense_hdr(sdp, NULL, &sshdr);
		}
	} else {
		hba->curr_dev_pwr_mode = UFS_POWERDOWN_PWR_MODE;
	}

	return ret;
}

static void ufs_sec_reset_device(struct ufs_hba *hba)
{
	unsigned long flags;

	spin_lock_irqsave(hba->host->host_lock, flags);

	hba->force_reset = true;
	ufs_sec_set_skip_flush(true);
	hba->ufshcd_state = UFSHCD_STATE_EH_SCHEDULED_FATAL;

	queue_work(hba->eh_wq, &hba->eh_work);

	spin_unlock_irqrestore(hba->host->host_lock, flags);

	flush_work(&hba->eh_work);

	ufs_sec_set_skip_flush(false);
}

static void ufs_sec_scsi_sanitize_inquiry_string(unsigned char *s, int len)
{
	int terminated = 0;

	for (; len > 0; (--len, ++s)) {
		if (*s == 0)
			terminated = 1;
		if (terminated || *s < 0x20 || *s > 0x7e)
			*s = ' ';
	}
}

static int ufs_sec_update_rev_info_inquiry(struct ufs_hba *hba)
{
	struct scsi_device *sdp;
	const unsigned char cdb[6] = { INQUIRY, 0, 0, 0, 36, 0 };
	int retries;
	int ret = 0;
	int resid;
	unsigned char inq_result[36] = { 0, };
	struct scsi_failure failure_defs[] = {
		/*
		 * not-ready to ready transition [asc/ascq=0x28/0x0] or
		 * power-on, reset [asc/ascq=0x29/0x0], continue. INQUIRY
		 * should not yield UNIT_ATTENTION but many buggy devices do
		 * so anyway.
		 */
		{
			.sense = UNIT_ATTENTION,
			.asc = 0x28,
			.result = SAM_STAT_CHECK_CONDITION,
		},
		{
			.sense = UNIT_ATTENTION,
			.asc = 0x29,
			.result = SAM_STAT_CHECK_CONDITION,
		},
		{
			.allowed = 1,
			.result = DID_TIME_OUT << 16,
		},
		{}
	};
	struct scsi_failures failures = {
		.total_allowed = 3,
		.failure_definitions = failure_defs,
	};
	const struct scsi_exec_args args = {
		.resid = &resid,
		.failures = &failures,
	};

	ufshcd_hold(hba);

	__shost_for_each_device(sdp, hba->host) {
		memset(inq_result, 0, sdp->inquiry_len);

		for (retries = 3; retries > 0; --retries) {
			ret = scsi_execute_cmd(sdp, cdb, REQ_OP_DRV_IN,
					inq_result,
					sdp->inquiry_len, 10 * HZ, 3, &args);
			if (ret == 0)
				break;
		}

		if (ret < 0)
			break;

		ufs_sec_scsi_sanitize_inquiry_string(&inq_result[8], 8);
		ufs_sec_scsi_sanitize_inquiry_string(&inq_result[16], 16);
		ufs_sec_scsi_sanitize_inquiry_string(&inq_result[32], 4);

		memcpy(sdp->inquiry, inq_result, sdp->inquiry_len);
	}

	ufshcd_release(hba);

	return ret;
}

static int ufs_sec_recovery_device(struct ufs_hba *hba, struct device *dev)
{
	struct scsi_device *sdp_wlu = hba->ufs_device_wlun;
	struct scsi_device *sdp;
	u32 ahit_backup = hba->ahit;
	unsigned long flags;
	int ret = 0;

#if IS_ENABLED(CONFIG_SCSI_UFS_TEST_MODE)
	dev_err(dev, "it is not allowed if test mode is enabled\n");
	return -EINVAL;
#endif

	ufshcd_rpm_get_sync(hba);

	spin_lock_irqsave(hba->host->host_lock, flags);

	if (sdp_wlu && scsi_device_online(sdp_wlu))
		ret = scsi_device_get(sdp_wlu);
	else
		ret = -ENODEV;

	spin_unlock_irqrestore(hba->host->host_lock, flags);

	if (ret)
		goto resume_rpm;

	/* set SDEV_QUIESCE */
	shost_for_each_device(sdp, hba->host)
		scsi_device_quiesce(sdp);

	/* wait for clear outstanding requests after queue quiesce */
	if (ufs_sec_wait_for_clear_pending(hba, USEC_PER_SEC)) {
		dev_err(dev, "doorbell clr timedout 1s.\n");
		ret = -ETIMEDOUT;
		goto resume_scsi_dev;
	}

	/* disable AH8 */
	ufshcd_auto_hibern8_update(hba, 0);

	ret = ufs_sec_send_pon(hba);
	if (ret) {
		/* if PON fails, do not reset UFS device */
		dev_err(dev, "pon failed.(%d)\n", ret);
		ret = -EBUSY;
	} else {
		/* reset UFS by eh_work */
		ufs_sec_reset_device(hba);
	}

	/* enable AH8 after UFS reset */
	ufshcd_auto_hibern8_update(hba, ahit_backup);

resume_scsi_dev:
	/* set SDEV_RUNNING */
	shost_for_each_device(sdp, hba->host)
		scsi_device_resume(sdp);

	scsi_device_put(sdp_wlu);

	if (ufs_sec_update_rev_info_inquiry(hba))
		dev_err(dev, "update inquiry data failed.\n");

resume_rpm:
	ufshcd_rpm_put(hba);

	return ret;
}

static ssize_t ufs_sec_post_ffu_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	int ret = 0;

	/* check product name string */
	if (strncmp(buf, (char *)hba->dev_info.model, strlen(hba->dev_info.model)))
		return -EINVAL;

	dev_info(dev, "post_ffu start\n");

	ret = ufs_sec_recovery_device(hba, dev);
	if (ret) {
		dev_err(dev, "post_ffu error(%d).\n", ret);
		return ret;
	}

	dev_info(dev, "post_ffu finish\n");

	return count;
}
static DEVICE_ATTR(post_ffu, 0220, NULL, ufs_sec_post_ffu_store);

static struct attribute *sec_ufs_info_attributes[] = {
	&dev_attr_un.attr,
	&dev_attr_lt.attr,
	&dev_attr_flt.attr,
	&dev_attr_eli.attr,
	&dev_attr_ic.attr,
	&dev_attr_shi.attr,
	&dev_attr_hist.attr,
	&dev_attr_man_id.attr,
	&dev_attr_post_ffu.attr,
	NULL
};

static struct attribute_group sec_ufs_info_attribute_group = {
	.attrs	= sec_ufs_info_attributes,
};
/* UFS info nodes : end */

#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
/* UFS phy tune nodes : begin */

static ssize_t ufs_sec_start_tune_phy_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	struct ufs_qcom_host *host = ufshcd_get_variant(hba);
	int ret = 0;

	ret = ufs_sec_phy_alloc_bsp_tuning(host->generic_phy);
	if (ret)
		return snprintf(buf, PAGE_SIZE, "start_tune_phy return %d.\n", ret);

	ufs_sec_phy_clear_bsp_tuning(host->generic_phy);

	if (!get_vdi_member(sec_ptt)) {
		get_vdi_member(sec_ptt) = devm_kzalloc(dev,
				sizeof(struct ufs_sec_phy_tuning),
				GFP_KERNEL);
		get_vdi_member(sec_ptt)->entries = devm_kzalloc(dev,
				sizeof(struct sec_phy_tuning_entry) * UFS_SEC_MAX_TUNING,
				GFP_KERNEL);

		get_vdi_member(sec_pv) = devm_kzalloc(dev,
				sizeof(struct ufs_sec_phy_value),
				GFP_KERNEL);
		get_vdi_member(sec_pv)->entries = devm_kzalloc(dev,
				sizeof(struct sec_phy_value_entry) * UFS_SEC_MAX_TUNING,
				GFP_KERNEL);
	} else {
		memset(get_vdi_member(sec_ptt)->entries, 0x0,
				sizeof(struct sec_phy_tuning_entry));
	}

	get_vdi_member(sec_ptt)->count = 0;

	return snprintf(buf, PAGE_SIZE, "start_tune_phy done.\n");
}
static DEVICE_ATTR(start_tune_phy, 0440, ufs_sec_start_tune_phy_show, NULL);

static ssize_t ufs_sec_end_tune_phy_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	struct ufs_qcom_host *host = ufshcd_get_variant(hba);
	int ret = 0;

	if (!get_vdi_member(sec_ptt))
		return -ENOMEM;

	ufs_sec_phy_free_bsp_tuning(host->generic_phy);

	memset(get_vdi_member(sec_ptt)->entries, 0x0,
			sizeof(struct sec_phy_tuning_entry));
	get_vdi_member(sec_ptt)->count = 0;

	ret = ufs_sec_recovery_device(hba, dev);
	dev_info(dev, "end_tune_phy returns %d\n", ret);
	if (ret)
		return snprintf(buf, PAGE_SIZE, "end_tune_phy return %d.\n", ret);
	else
		return snprintf(buf, PAGE_SIZE, "end_tune_phy done.\n");

}
static DEVICE_ATTR(end_tune_phy, 0440, ufs_sec_end_tune_phy_show, NULL);

static ssize_t ufs_sec_change_phy_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct sec_phy_tuning_entry *entries = NULL;
	int len = 0;
	int i = 0;

	if (!get_vdi_member(sec_ptt))
		return -ENOMEM;

	entries = get_vdi_member(sec_ptt)->entries;

	len += snprintf(buf + len, PAGE_SIZE - len,
			"%2s: %6s: %5s: %7s\n",
			"No", "offset", "value", "ent_cnt");

	for (i = 0; i < get_vdi_member(sec_ptt)->count; i++) {
		len += snprintf(buf + len, PAGE_SIZE - len,
				"%2d: 0x%4x: 0x%3x: %7d\n",
				i,
				entries[i].reg_offset,
				entries[i].tuning_val,
				entries[i].entry_cnt);
	}

	return len;
}

static ssize_t ufs_sec_change_phy_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	struct ufs_qcom_host *host = ufshcd_get_variant(hba);
	struct sec_phy_tuning_entry *entries = NULL;
	u32 value, offset;
	int entry_cnt = 0;
	int i = 0;

	if (!get_vdi_member(sec_ptt))
		return -ENOMEM;

	if (sscanf(buf, "%x %x", &offset, &value) != 2)
		return -EINVAL;

	if (offset > UFS_SEC_PHY_BASE) {
		offset -= UFS_SEC_PHY_BASE;
		if (offset > UFS_SEC_PHY_COM_SIZE)
			return -ENXIO;
	}

	// check if the value is correct
	if (value > 0xff)
		return -EINVAL;

	entries = get_vdi_member(sec_ptt)->entries;

	for (i = 0; i < get_vdi_member(sec_ptt)->count; i++) {
		if (entries[i].reg_offset == offset)
			break;
	}
	if (i >= UFS_SEC_MAX_TUNING)
		return -ERANGE;

	entry_cnt = ufs_sec_phy_add_bsp_tuning(host->generic_phy, value, offset);

	entries[i].device_id = 0;
	entries[i].tuning_val = value;
	entries[i].reg_offset = offset;
	entries[i].entry_cnt = entry_cnt;
	if (get_vdi_member(sec_ptt)->count <= i)
		get_vdi_member(sec_ptt)->count++;

	dev_info(dev, "change_phy 0x%x to 0x%x entry_count %d.\n",
			offset, value, entry_cnt);

	return count;
}
static DEVICE_ATTR(change_phy, 0660, ufs_sec_change_phy_show, ufs_sec_change_phy_store);

static ssize_t ufs_sec_read_phy_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct sec_phy_value_entry *entries = NULL;
	int len = 0;
	int i = 0;

	if (!get_vdi_member(sec_pv))
		return -ENOMEM;

	entries = get_vdi_member(sec_pv)->entries;

	len += snprintf(buf + len, PAGE_SIZE - len,
			"%2s: %6s: %5s\n",
			"No", "offset", "value");

	for (i = 0; i < get_vdi_member(sec_pv)->count; i++) {
		len += snprintf(buf + len, PAGE_SIZE - len,
				"%2d: 0x%4x: 0x%3x\n",
				i,
				entries[i].reg_offset,
				entries[i].val);
	}

	memset(get_vdi_member(sec_pv)->entries, 0x0, sizeof(struct sec_phy_value_entry));
	get_vdi_member(sec_pv)->count = 0;

	return len;
}

static ssize_t ufs_sec_read_phy_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	struct ufs_qcom_host *host = ufshcd_get_variant(hba);
	struct sec_phy_value_entry *entries = NULL;
	u32 offset = 0;
	u32 value = 0;
	int ret = 0;
	int i = 0;

	if (!get_vdi_member(sec_pv))
		return -ENOMEM;

	if (sscanf(buf, "%x", &offset) != 1)
		return -EINVAL;

	if (offset > UFS_SEC_PHY_BASE) {
		offset -= UFS_SEC_PHY_BASE;
		if (offset > UFS_SEC_PHY_COM_SIZE)
			return -ENXIO;
	}

	ufshcd_rpm_get_sync(hba);
	ufshcd_hold(hba);

	ret = ufs_sec_phy_get_register_value(host->generic_phy, offset, &value);
	if (ret) {
		ret = -EIO;
		goto out;
	}

	entries = get_vdi_member(sec_pv)->entries;

	for (i = 0; i < get_vdi_member(sec_pv)->count; i++) {
		if (entries[i].reg_offset == offset)
			break;
	}
	if (i >= UFS_SEC_MAX_TUNING) {
		ret = -ERANGE;
		goto out;
	}

	entries[i].val = value;
	entries[i].reg_offset = offset;
	if (get_vdi_member(sec_pv)->count <= i)
		get_vdi_member(sec_pv)->count++;

	dev_info(dev, "read_phy 0x%x : 0x%x.\n", offset, value);

out:
	ufshcd_release(hba);
	ufshcd_rpm_put(hba);

	return ret ? ret : count;
}
static DEVICE_ATTR(read_phy, 0660, ufs_sec_read_phy_show, ufs_sec_read_phy_store);

static ssize_t ufs_sec_change_tx_eq_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	u32 value[4] = { 0, };
	int len = 0;
	int ret = 0;
	int i = 0;

	ufshcd_rpm_get_sync(hba);
	ufshcd_hold(hba);

	for (i = 0; i < hba->pwr_info.lane_tx; i++) {
		ret = ufshcd_dme_get(hba, UIC_ARG_MIB_SEL(TX_HS_EQUALIZER, i), &value[i]);
		if (ret) {
			pr_err("%s: local lane %d ret %d.\n", __func__, i, ret);
			goto out;
		}

		ret = ufshcd_dme_peer_get(hba, UIC_ARG_MIB_SEL(TX_HS_EQUALIZER, i), &value[2 + i]);
		if (ret) {
			pr_err("%s: peer lane %d ret %d.\n", __func__, i, ret);
			goto out;
		}
	}

	len += snprintf(buf + len, PAGE_SIZE - len,
			"%6s: %4s: %5s\n",
			"TX_EQ", "lane", "value");

	for (i = 0; i < 4; i++) {
		len += snprintf(buf + len, PAGE_SIZE - len,
				"%6s: %4d: 0x%x\n",
				(i < 2) ? "host" : "device",
				(i % 2) ? 1 : 0,
				value[i]);
	}

	dev_info(dev, "TX_HS_EQ : local 0x%x, peer 0x%x.\n", value[0], value[2]);

out:
	ufshcd_release(hba);
	ufshcd_rpm_put(hba);

	if (ret) {
		len += snprintf(buf + len, PAGE_SIZE - len,
				"getting TX_HS_EQ values is failed.\n");
	}

	return len;
}

static ssize_t ufs_sec_change_tx_eq_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	u32 peer = 0;
	u32 set_val = 0;
	int ret = 0;
	int i = 0;
	int (*set_eq)(struct ufs_hba *hba, u32 attr_sel, u32 mib_val);

	if (sscanf(buf, "%x %x", &peer, &set_val) != 2)
		return -EINVAL;

	if (peer < 0)
		return -EINVAL;

	if (set_val < 0 || set_val > 7)
		return -EINVAL;

	if (!!(peer))
		set_eq = ufshcd_dme_peer_set;
	else
		set_eq = ufshcd_dme_set;

	ufshcd_rpm_get_sync(hba);
	ufshcd_hold(hba);

	for (i = 0; i < hba->pwr_info.lane_tx; i++) {
		ret = set_eq(hba, UIC_ARG_MIB_SEL(TX_HS_EQUALIZER, i), set_val);
		if (ret) {
			dev_err(dev, "set %s lane %d TX_HS_EQ failed %d.\n",
					peer ? "peer" : "local", i, ret);
			break;
		}
		dev_info(dev, "set %s lane %d TX_HS_EQ 0x%x.\n",
				peer ? "peer" : "local", i, set_val);
	}

	ufshcd_release(hba);
	ufshcd_rpm_put(hba);

	return ret ? ret : count;
}
static DEVICE_ATTR(tx_eq, 0664, ufs_sec_change_tx_eq_show, ufs_sec_change_tx_eq_store);

static ssize_t ufs_sec_submit_phy_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = get_vdi_member(hba);
	int ret = 0;

	dev_info(dev, "submit_phy start\n");

	ret = ufs_sec_recovery_device(hba, dev);
	if (ret)
		dev_err(dev, "submit_phy error(%d).\n", ret);
	else
		dev_info(dev, "submit_phy finish\n");

	return snprintf(buf, PAGE_SIZE, "submit_phy return %d. check dmesg\n", ret);
}
static DEVICE_ATTR(submit_phy, 0440, ufs_sec_submit_phy_show, NULL);

static struct attribute *sec_ufs_phy_tune_attributes[] = {
	&dev_attr_start_tune_phy.attr,
	&dev_attr_end_tune_phy.attr,
	&dev_attr_change_phy.attr,
	&dev_attr_read_phy.attr,
	&dev_attr_tx_eq.attr,
	&dev_attr_submit_phy.attr,
	NULL
};

static struct attribute_group sec_ufs_phy_tune_attribute_group = {
	.attrs	= sec_ufs_phy_tune_attributes,
};
/* UFS phy tune nodes : end */
#endif

/* SEC s_info : begin */
static ssize_t SEC_UFS_s_info_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	char s_buf[UFS_S_INFO_SIZE] = {0, };

	if (sscanf(buf, "%511s", s_buf) != 1)
		return -EINVAL;

	snprintf(get_vdi_member(s_info), UFS_S_INFO_SIZE, "%s", s_buf);

	return count;
}

SEC_UFS_DATA_ATTR_RW(SEC_UFS_s_info, "%s\n", get_vdi_member(s_info));
/* SEC s_info : end */

/* UFS SEC HCGC : begin */
static ssize_t ufs_sec_hcgc_support_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	bool hcgc_support = false;
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;

	if (!ufs_hcgc) {
		dev_err(dev, "Device does not support hcgc.\n");
		goto out;
	}

	dev_info(dev, "HCGC : Device %s, Host %s.\n",
			ufs_hcgc->support ? "Support" : "Not support",
			ufs_hcgc->allow ? "Allow" : "Not allow");

	hcgc_support = ufs_hcgc->support && ufs_hcgc->allow;

out:
	return sprintf(buf, "%d\n", hcgc_support ? 1 : 0);
}
static DEVICE_ATTR(hcgc_support, 0444, ufs_sec_hcgc_support_show, NULL);

static ssize_t ufs_sec_hcgc_operation_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_hba *hba = dev_get_drvdata(dev);
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;
	u32 value = 0;
	int err = 0;

	if (kstrtou32(buf, 0, &value))
		return -EINVAL;

	/* if value has invalid value */
	if (value >= HCGC_OP_max) {
		dev_err(dev, "invalid value (%u)\n", value);
		return -EINVAL;
	}

	err = ufs_sec_hcgc_query_attr(hba, UPIU_QUERY_OPCODE_WRITE_ATTR,
			QUERY_ATTR_IDN_SEC_HCGC_OPERATION, &value);
	if (err) {
		dev_err(dev, "SEC HCGC set %u error. (err = %d)\n", value, err);
		atomic_inc(&ufs_hcgc->hcgc_op_err_cnt[value]);
		return err;
	}

	atomic_inc(&ufs_hcgc->hcgc_op_cnt[value]);
	ufs_hcgc->bHCGCOperation = value;

	return count;
}
static DEVICE_ATTR(hcgc_operation, 0220, NULL, ufs_sec_hcgc_operation_store);

static ssize_t ufs_sec_hcgc_state_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = dev_get_drvdata(dev);
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;
	int err = 0;
	u32 bHCGCState = HCGC_STATE_max;

	err = ufs_sec_hcgc_query_attr(hba, UPIU_QUERY_OPCODE_READ_ATTR,
			QUERY_ATTR_IDN_SEC_HCGC_STATE, &bHCGCState);
	if (err) {
		dev_err(dev, "%s: get hcgc_status failure. (err = %d)\n",
				__func__, err);
		return err;
	}

	/* if state value is invalid, return error */
	if (bHCGCState >= HCGC_STATE_max) {
		dev_err(dev, "%s: invalid status (%u)\n", __func__, bHCGCState);
		return -EINVAL;
	}

	ufs_hcgc->bHCGCState = bHCGCState;

	return sprintf(buf, "%u\n", bHCGCState);
}
static DEVICE_ATTR(hcgc_state, 0444, ufs_sec_hcgc_state_show, NULL);

static ssize_t ufs_sec_hcgc_availsize_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = dev_get_drvdata(dev);
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;
	int err = 0;
	u32 wHCGCAvailSize = 0;

	err = ufs_sec_hcgc_query_attr(hba, UPIU_QUERY_OPCODE_READ_ATTR,
			QUERY_ATTR_IDN_SEC_HCGC_AVAIL_SIZE, &wHCGCAvailSize);
	if (err) {
		dev_err(dev, "%s: get hcgc_availsize failure. (err = %d)\n", __func__, err);
		return err;
	}

	ufs_hcgc->wHCGCAvailSize = wHCGCAvailSize;

	return sprintf(buf, "%u\n", wHCGCAvailSize);
}
static DEVICE_ATTR(hcgc_availsize, 0444, ufs_sec_hcgc_availsize_show, NULL);

static ssize_t ufs_sec_hcgc_size_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = dev_get_drvdata(dev);
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;
	int err = 0;
	u32 wHCGCSize = 0;

	err = ufs_sec_hcgc_query_attr(hba, UPIU_QUERY_OPCODE_READ_ATTR,
			QUERY_ATTR_IDN_SEC_HCGC_SIZE, &wHCGCSize);
	if (err) {
		dev_err(dev, "%s: get hcgc_size failure. (err = %d)\n", __func__, err);
		return err;
	}

	ufs_hcgc->wHCGCSize = wHCGCSize;

	return sprintf(buf, "%u\n", wHCGCSize);
}

static ssize_t ufs_sec_hcgc_size_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	struct ufs_hba *hba = dev_get_drvdata(dev);
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;
	u32 value = 0;
	int err = 0;

	if (kstrtou32(buf, 0, &value))
		return -EINVAL;

	/* TBD : check value range */
	if (value > 0xFFFF)
		return -EINVAL;

	/* if same as before, return */
	if (ufs_hcgc->wHCGCSize == value)
		return count;

	err = ufs_sec_hcgc_query_attr(hba, UPIU_QUERY_OPCODE_WRITE_ATTR,
			QUERY_ATTR_IDN_SEC_HCGC_SIZE, &value);
	if (err) {
		dev_err(dev, "%s: set hcgc_size to %u failure. (err = %d)\n",
				__func__, value, err);
		return err;
	}

	ufs_hcgc->wHCGCSize = value;

	return count;
}
static DEVICE_ATTR(hcgc_size, 0664, ufs_sec_hcgc_size_show, ufs_sec_hcgc_size_store);

static ssize_t ufs_sec_hcgc_ratio_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_hba *hba = dev_get_drvdata(dev);
	struct ufs_sec_hcgc_info *ufs_hcgc = ufs_sec_features.ufs_hcgc;
	int err = 0;
	u32 bHCGCRatio = 0;

	err = ufs_sec_hcgc_query_attr(hba, UPIU_QUERY_OPCODE_READ_ATTR,
			QUERY_ATTR_IDN_SEC_HCGC_RATIO, &bHCGCRatio);
	if (err) {
		dev_err(dev, "%s: get hcgc_ratio failure. (err = %d)\n", __func__, err);
		return err;
	}

	ufs_hcgc->bHCGCRatio = bHCGCRatio;

	return sprintf(buf, "%u\n", bHCGCRatio);
}
static DEVICE_ATTR(hcgc_ratio, 0444, ufs_sec_hcgc_ratio_show, NULL);

static struct attribute *sec_ufs_hcgc_attributes[] = {
	&dev_attr_hcgc_support.attr,
	&dev_attr_hcgc_operation.attr,
	&dev_attr_hcgc_state.attr,
	&dev_attr_hcgc_availsize.attr,
	&dev_attr_hcgc_size.attr,
	&dev_attr_hcgc_ratio.attr,
	NULL
};

static struct attribute_group sec_ufs_hcgc_attribute_group = {
	.attrs	= sec_ufs_hcgc_attributes,
};
/* UFS SEC HCGC : end */

/* VLU : begin */
#define SEC_VLU_READY 0			// ENABLE : provisioned
#define SEC_VLU_NOT_SUPPORT 1		// old FW
#define SEC_VLU_NOT_PROVISIONED 2	// DISABLE : not provisioned

/* sysfs-node named "vlu_support" is created only for UFS v4.0 or later */
static ssize_t ufs_sec_vlu_support_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_sec_vlu_info *ufs_vlu = ufs_sec_features.ufs_vlu;
	struct ufs_hba *hba = get_vdi_member(hba);
	int vlu_support = SEC_VLU_NOT_SUPPORT;

	if (!ufs_vlu) {
		dev_err(dev, "Device does not support vlu.\n");
		goto out;
	}

	if (!ufs_vlu->support) {
		/* update vendor_spec_feature_sup */
		ufs_sec_get_vendor_spec_feature(hba);
		/* update vlu support */
		ufs_vlu->support = ufs_sec_check_vendor_spec_feature(UFS_VENDOR_DEV_VLU);
	}

	if (!(ufs_vlu->allow && ufs_vlu->support))
		vlu_support = SEC_VLU_NOT_SUPPORT;
	else if (!ufs_vlu->provisioned)
		vlu_support = SEC_VLU_NOT_PROVISIONED;
	else
		vlu_support = SEC_VLU_READY;

	dev_info(dev, "vlu_support returns %d: %s VLU, Device %s, Provisioned %s.\n",
			vlu_support,
			ufs_vlu->allow ? "Allow" : "Not allow",
			ufs_vlu->support ? "Support" : "Not support",
			ufs_vlu->provisioned ? "done" : "no");

out:
	return sprintf(buf, "%d\n", vlu_support);
}
static DEVICE_ATTR(vlu_support, 0444, ufs_sec_vlu_support_show, NULL);

static struct attribute *sec_ufs_vlu_attributes[] = {
	&dev_attr_vlu_support.attr,
	NULL
};

static struct attribute_group sec_ufs_vlu_attribute_group = {
	.attrs	= sec_ufs_vlu_attributes,
};
/* VLU : end */

/* SEC next WB : begin */
static void ufs_sec_wb_info_backup(struct ufs_sec_wb_info *backup)
{
	SEC_UFS_WB_INFO_BACKUP(enable_cnt);
	SEC_UFS_WB_INFO_BACKUP(disable_cnt);
	SEC_UFS_WB_INFO_BACKUP(amount_kb);
	SEC_UFS_WB_INFO_BACKUP(err_cnt);

	backup->state_ts = jiffies;
}

static ssize_t ufs_sec_wb_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct ufs_sec_wb_info *wb_info_backup = ufs_sec_features.ufs_wb_backup;
	struct ufs_sec_wb_info *wb_info = ufs_sec_features.ufs_wb;
	long hours = 0;
	int len = 0;

	wb_info->state_ts = jiffies;
	hours = jiffies_to_msecs(wb_info->state_ts - wb_info_backup->state_ts) / 1000;	/* sec */
	hours = (hours + 60) / (60 * 60);	/* round up to hours */

	len = sprintf(buf, "\"TWCTRLCNT\":\"%llu\","
			"\"TWCTRLERRCNT\":\"%llu\","
			"\"TWDAILYMB\":\"%llu\","
			"\"TWTOTALMB\":\"%llu\","
			"\"TWhours\":\"%ld\"\n",
			(wb_info->enable_cnt + wb_info->disable_cnt),
			wb_info->err_cnt,    /* total error count */
			(wb_info->amount_kb >> 10),         /* WB write daily : MB */
			(wb_info_backup->amount_kb >> 10),    /* WB write total : MB */
			hours);

	ufs_sec_wb_info_backup(wb_info_backup);
	return len;
}
static DEVICE_ATTR(SEC_UFS_TW_info, 0444, ufs_sec_wb_info_show, NULL);
/* SEC next WB : end */

/* SEC error info : begin */
static ssize_t SEC_UFS_op_cnt_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(op_cnt, HW_RESET_cnt);
	SEC_UFS_ERR_INFO_BACKUP(op_cnt, link_startup_cnt);
	SEC_UFS_ERR_INFO_BACKUP(op_cnt, Hibern8_enter_cnt);
	SEC_UFS_ERR_INFO_BACKUP(op_cnt, Hibern8_exit_cnt);
	SEC_UFS_ERR_INFO_BACKUP(op_cnt, AH8_err_cnt);

	return count;
}

static ssize_t SEC_UFS_uic_cmd_cnt_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_TEST_MODE_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_GET_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_SET_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_PEER_GET_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_PEER_SET_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_POWERON_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_POWEROFF_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_ENABLE_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_RESET_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_END_PT_RST_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_LINK_STARTUP_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_HIBER_ENTER_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, DME_HIBER_EXIT_err);

	return count;
}

static ssize_t SEC_UFS_uic_err_cnt_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, PAERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, DLERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, DL_PA_INIT_ERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, DL_NAC_RCVD_ERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, DL_TC_REPLAY_ERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, DL_FC_PROTECT_ERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, NLERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, TLERR_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, DMEERR_cnt);

	return count;
}

static ssize_t SEC_UFS_fatal_cnt_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(Fatal_err_cnt, DFE);
	SEC_UFS_ERR_INFO_BACKUP(Fatal_err_cnt, CFE);
	SEC_UFS_ERR_INFO_BACKUP(Fatal_err_cnt, SBFE);
	SEC_UFS_ERR_INFO_BACKUP(Fatal_err_cnt, CEFE);
	SEC_UFS_ERR_INFO_BACKUP(Fatal_err_cnt, LLE);

	return count;
}

static ssize_t SEC_UFS_utp_cnt_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTMR_query_task_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTMR_abort_task_cnt);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTR_read_err);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTR_write_err);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTR_sync_cache_err);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTR_unmap_err);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTR_etc_err);

	return count;
}

static ssize_t SEC_UFS_query_cnt_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, NOP_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, R_Desc_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, W_Desc_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, R_Attr_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, W_Attr_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, R_Flag_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, Set_Flag_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, Clear_Flag_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, Toggle_Flag_err);

	return count;
}

static ssize_t SEC_UFS_err_sum_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(op_cnt, op_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_cmd_cnt, UIC_cmd_err);
	SEC_UFS_ERR_INFO_BACKUP(UIC_err_cnt, UIC_err);
	SEC_UFS_ERR_INFO_BACKUP(Fatal_err_cnt, Fatal_err);
	SEC_UFS_ERR_INFO_BACKUP(UTP_cnt, UTP_err);
	SEC_UFS_ERR_INFO_BACKUP(Query_cnt, Query_err);

	return count;
}

static ssize_t sense_err_count_store(struct device *dev,
		struct device_attribute *attr, const char *buf, size_t count)
{
	if ((buf[0] != 'C' && buf[0] != 'c') || (count != 1))
		return -EINVAL;

	SEC_UFS_ERR_INFO_BACKUP(sense_cnt, scsi_medium_err);
	SEC_UFS_ERR_INFO_BACKUP(sense_cnt, scsi_hw_err);

	return count;
}

SEC_UFS_DATA_ATTR_RW(SEC_UFS_op_cnt, "\"HWRESET\":\"%u\",\"LINKFAIL\":\"%u\""
		",\"H8ENTERFAIL\":\"%u\",\"H8EXITFAIL\":\"%u\""
		",\"AH8ERR\":\"%u\"\n",
		get_err_member(op_cnt).HW_RESET_cnt,
		get_err_member(op_cnt).link_startup_cnt,
		get_err_member(op_cnt).Hibern8_enter_cnt,
		get_err_member(op_cnt).Hibern8_exit_cnt,
		get_err_member(op_cnt).AH8_err_cnt);

SEC_UFS_DATA_ATTR_RW(SEC_UFS_uic_cmd_cnt, "\"TESTMODE\":\"%u\""
		",\"DME_GET\":\"%u\",\"DME_SET\":\"%u\",\"DME_PGET\":\"%u\""
		",\"DME_PSET\":\"%u\",\"PWRON\":\"%u\",\"PWROFF\":\"%u\""
		",\"DME_EN\":\"%u\",\"DME_RST\":\"%u\",\"EPRST\":\"%u\""
		",\"LINKSTARTUP\":\"%u\",\"H8ENTER\":\"%u\""
		",\"H8EXIT\":\"%u\"\n",
		get_err_member(UIC_cmd_cnt).DME_TEST_MODE_err,
		get_err_member(UIC_cmd_cnt).DME_GET_err,
		get_err_member(UIC_cmd_cnt).DME_SET_err,
		get_err_member(UIC_cmd_cnt).DME_PEER_GET_err,
		get_err_member(UIC_cmd_cnt).DME_PEER_SET_err,
		get_err_member(UIC_cmd_cnt).DME_POWERON_err,
		get_err_member(UIC_cmd_cnt).DME_POWEROFF_err,
		get_err_member(UIC_cmd_cnt).DME_ENABLE_err,
		get_err_member(UIC_cmd_cnt).DME_RESET_err,
		get_err_member(UIC_cmd_cnt).DME_END_PT_RST_err,
		get_err_member(UIC_cmd_cnt).DME_LINK_STARTUP_err,
		get_err_member(UIC_cmd_cnt).DME_HIBER_ENTER_err,
		get_err_member(UIC_cmd_cnt).DME_HIBER_EXIT_err);

SEC_UFS_DATA_ATTR_RW(SEC_UFS_uic_err_cnt, "\"PAERR\":\"%u\""
		",\"DLERR\":\"%u\""
		",\"DLPAINITERROR\":\"%u\",\"DLNAC\":\"%u\""
		",\"DLTCREPLAY\":\"%u\",\"DLFCX\":\"%u\""
		",\"NLERR\":\"%u\",\"TLERR\":\"%u\""
		",\"DMEERR\":\"%u\"\n",
		get_err_member(UIC_err_cnt).PAERR_cnt,
		get_err_member(UIC_err_cnt).DLERR_cnt,
		get_err_member(UIC_err_cnt).DL_PA_INIT_ERR_cnt,
		get_err_member(UIC_err_cnt).DL_NAC_RCVD_ERR_cnt,
		get_err_member(UIC_err_cnt).DL_TC_REPLAY_ERR_cnt,
		get_err_member(UIC_err_cnt).DL_FC_PROTECT_ERR_cnt,
		get_err_member(UIC_err_cnt).NLERR_cnt,
		get_err_member(UIC_err_cnt).TLERR_cnt,
		get_err_member(UIC_err_cnt).DMEERR_cnt);

SEC_UFS_DATA_ATTR_RW(SEC_UFS_fatal_cnt, "\"DFE\":\"%u\",\"CFE\":\"%u\""
		",\"SBFE\":\"%u\",\"CEFE\":\"%u\",\"LLE\":\"%u\"\n",
		get_err_member(Fatal_err_cnt).DFE,
		get_err_member(Fatal_err_cnt).CFE,
		get_err_member(Fatal_err_cnt).SBFE,
		get_err_member(Fatal_err_cnt).CEFE,
		get_err_member(Fatal_err_cnt).LLE);

SEC_UFS_DATA_ATTR_RW(SEC_UFS_utp_cnt, "\"UTMRQTASK\":\"%u\""
		",\"UTMRATASK\":\"%u\",\"UTRR\":\"%u\",\"UTRW\":\"%u\""
		",\"UTRSYNCCACHE\":\"%u\",\"UTRUNMAP\":\"%u\""
		",\"UTRETC\":\"%u\"\n",
		get_err_member(UTP_cnt).UTMR_query_task_cnt,
		get_err_member(UTP_cnt).UTMR_abort_task_cnt,
		get_err_member(UTP_cnt).UTR_read_err,
		get_err_member(UTP_cnt).UTR_write_err,
		get_err_member(UTP_cnt).UTR_sync_cache_err,
		get_err_member(UTP_cnt).UTR_unmap_err,
		get_err_member(UTP_cnt).UTR_etc_err);

SEC_UFS_DATA_ATTR_RW(SEC_UFS_query_cnt, "\"NOPERR\":\"%u\",\"R_DESC\":\"%u\""
		",\"W_DESC\":\"%u\",\"R_ATTR\":\"%u\",\"W_ATTR\":\"%u\""
		",\"R_FLAG\":\"%u\",\"S_FLAG\":\"%u\",\"C_FLAG\":\"%u\""
		",\"T_FLAG\":\"%u\"\n",
		get_err_member(Query_cnt).NOP_err,
		get_err_member(Query_cnt).R_Desc_err,
		get_err_member(Query_cnt).W_Desc_err,
		get_err_member(Query_cnt).R_Attr_err,
		get_err_member(Query_cnt).W_Attr_err,
		get_err_member(Query_cnt).R_Flag_err,
		get_err_member(Query_cnt).Set_Flag_err,
		get_err_member(Query_cnt).Clear_Flag_err,
		get_err_member(Query_cnt).Toggle_Flag_err);

/* daily err sum */
SEC_UFS_DATA_ATTR_RW(SEC_UFS_err_sum, "\"OPERR\":\"%u\",\"UICCMD\":\"%u\""
		",\"UICERR\":\"%u\",\"FATALERR\":\"%u\",\"UTPERR\":\"%u\""
		",\"QUERYERR\":\"%u\"\n",
		get_err_member(op_cnt).op_err,
		get_err_member(UIC_cmd_cnt).UIC_cmd_err,
		get_err_member(UIC_err_cnt).UIC_err,
		get_err_member(Fatal_err_cnt).Fatal_err,
		get_err_member(UTP_cnt).UTP_err,
		get_err_member(Query_cnt).Query_err);

SEC_UFS_DATA_ATTR_RW(sense_err_count, "\"MEDIUM\":\"%u\",\"HWERR\":\"%u\"\n",
		get_err_member(sense_cnt).scsi_medium_err,
		get_err_member(sense_cnt).scsi_hw_err);

/* accumulated err sum */
SEC_UFS_DATA_ATTR_RO(SEC_UFS_err_summary,
		"OPERR : %u, UICCMD : %u, UICERR : %u, FATALERR : %u"
		", UTPERR : %u, QUERYERR : %u\n"
		"MEDIUM : %u, HWERR : %u\n"
		"ILLEGAL_REQ : %u, DATA_PROT : %u, OTHERS : %u\n",
		SEC_UFS_ERR_INFO_GET_VALUE(op_cnt, op_err),
		SEC_UFS_ERR_INFO_GET_VALUE(UIC_cmd_cnt, UIC_cmd_err),
		SEC_UFS_ERR_INFO_GET_VALUE(UIC_err_cnt, UIC_err),
		SEC_UFS_ERR_INFO_GET_VALUE(Fatal_err_cnt, Fatal_err),
		SEC_UFS_ERR_INFO_GET_VALUE(UTP_cnt, UTP_err),
		SEC_UFS_ERR_INFO_GET_VALUE(Query_cnt, Query_err),
		SEC_UFS_ERR_INFO_GET_VALUE(sense_cnt, scsi_medium_err),
		SEC_UFS_ERR_INFO_GET_VALUE(sense_cnt, scsi_hw_err),
		SEC_UFS_ERR_INFO_GET_VALUE(sense_cnt, scsi_illegal_req),
		SEC_UFS_ERR_INFO_GET_VALUE(sense_cnt, scsi_data_prot),
		SEC_UFS_ERR_INFO_GET_VALUE(sense_cnt, scsi_others));

static struct attribute *sec_ufs_error_attributes[] = {
	&dev_attr_SEC_UFS_op_cnt.attr,
	&dev_attr_SEC_UFS_uic_cmd_cnt.attr,
	&dev_attr_SEC_UFS_uic_err_cnt.attr,
	&dev_attr_SEC_UFS_fatal_cnt.attr,
	&dev_attr_SEC_UFS_utp_cnt.attr,
	&dev_attr_SEC_UFS_query_cnt.attr,
	&dev_attr_SEC_UFS_err_sum.attr,
	&dev_attr_sense_err_count.attr,
	&dev_attr_SEC_UFS_err_summary.attr,
	&dev_attr_SEC_UFS_TW_info.attr,
	&dev_attr_SEC_UFS_s_info.attr,
	NULL
};

static struct attribute_group sec_ufs_error_attribute_group = {
	.attrs	= sec_ufs_error_attributes,
};
/* SEC error info : end */

/* SEC cmd log : begin */
static ssize_t ufs_sec_cmd_log_show(struct device *dev,
		struct device_attribute *attr, char *buf)
{
	struct ufs_sec_cmd_log_info *ufs_cmd_log =
		ufs_sec_features.ufs_cmd_log;
	struct ufs_sec_cmd_log_entry *entry = NULL;
	int i = (ufs_cmd_log->pos + UFS_SEC_CMD_LOGGING_MAX
			- UFS_SEC_CMD_LOGNODE_MAX);
	int idx = 0;
	int len = 0;

	len += snprintf(buf + len, PAGE_SIZE - len,
			"%2s: %10s: %2s %3s %4s %9s %6s %16s\n",
			"No", "log string", "lu", "tag",
			"c_id", "lba", "length", "time");

	for (idx = 0; idx < UFS_SEC_CMD_LOGNODE_MAX; idx++, i++) {
		i %= UFS_SEC_CMD_LOGGING_MAX;
		entry = &ufs_cmd_log->entries[i];
		len += snprintf(buf + len, PAGE_SIZE - len,
				"%2d: %10s: %2d %3d 0x%02x %9u %6d %16llu\n",
				idx,
				entry->str, entry->lun, entry->tag,
				entry->cmd_id, entry->lba,
				entry->transfer_len, entry->tstamp);
	}

	return len;
}
static DEVICE_ATTR(cmd_log, 0440, ufs_sec_cmd_log_show, NULL);

static struct attribute *sec_ufs_cmd_log_attributes[] = {
	&dev_attr_cmd_log.attr,
	NULL
};

static struct attribute_group sec_ufs_cmd_log_attribute_group = {
	.attrs	= sec_ufs_cmd_log_attributes,
};
/* SEC cmd log : end */

static int ufs_sec_create_sysfs_dev(struct ufs_hba *hba)
{
#if IS_ENABLED(CONFIG_DRV_SAMSUNG)
	if (!sec_ufs_node_dev)
		sec_ufs_node_dev = sec_device_create(hba, "ufs");
#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
	if (!sec_ufs_phy_tune_dev)
		sec_ufs_phy_tune_dev = sec_device_create(hba, "phy_tune");
#endif
#endif

	if (IS_ERR_OR_NULL(sec_ufs_node_dev)) {
		dev_err(sec_ufs_node_dev, "Fail to create sysfs dev\n");
		return -ENODEV;
	}

	return 0;
}

static void ufs_sec_create_sysfs_group(struct ufs_hba *hba, struct device *dev,
		const struct attribute_group *dev_attr_group,
		const char *group_name)
{
	int ret = 0;

	ret = sysfs_create_group(&dev->kobj, dev_attr_group);
	if (ret)
		dev_err(dev, "Failed to create %s sysfs group (err=%d)\n",
				group_name, ret);
}

static void ufs_sec_remove_sysfs_group(struct device *dev,
		const struct attribute_group *dev_attr_group)
{
	sysfs_remove_group(&dev->kobj, dev_attr_group);
}

void ufs_sec_add_sysfs_nodes(struct ufs_hba *hba)
{
	struct device *shost_dev = &(hba->host->shost_dev);
	struct ufs_dev_info *dev_info = &hba->dev_info;

	if (ufs_sec_is_err_cnt_allowed())
		ufs_sec_create_sysfs_group(hba, shost_dev,
				&sec_ufs_error_attribute_group, "sec_ufs_err");

	if (!ufs_sec_create_sysfs_dev(hba)) {
		ufs_sec_create_sysfs_group(hba, sec_ufs_node_dev,
				&sec_ufs_info_attribute_group, "sec_ufs_info");

		if (ufs_sec_features.ufs_cmd_log)
			ufs_sec_create_sysfs_group(hba, sec_ufs_node_dev,
					&sec_ufs_cmd_log_attribute_group,
					"sec_ufs_cmd_log");

		if (ufs_sec_is_hcgc_allowed())
			ufs_sec_create_sysfs_group(hba, sec_ufs_node_dev,
					&sec_ufs_hcgc_attribute_group,
					"sec_ufs_hcgc");

		if (dev_info->wspecversion >= 0x400 &&
				(ufs_sec_features.ufs_vlu &&
				 ufs_sec_features.ufs_vlu->allow))
			ufs_sec_create_sysfs_group(hba, sec_ufs_node_dev,
					&sec_ufs_vlu_attribute_group,
					"sec_ufs_vlu");

#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
		ufs_sec_create_sysfs_group(hba, sec_ufs_phy_tune_dev,
				&sec_ufs_phy_tune_attribute_group, "ufs_phy_tune");
#endif
	}
}

void ufs_sec_remove_sysfs_nodes(struct ufs_hba *hba)
{
	struct device *shost_dev = &(hba->host->shost_dev);

	if (shost_dev)
		ufs_sec_remove_sysfs_group(shost_dev,
				&sec_ufs_error_attribute_group);

	if (sec_ufs_node_dev) {
		ufs_sec_remove_sysfs_group(sec_ufs_node_dev,
				&sec_ufs_info_attribute_group);
		ufs_sec_remove_sysfs_group(sec_ufs_node_dev,
				&sec_ufs_cmd_log_attribute_group);
		ufs_sec_remove_sysfs_group(sec_ufs_node_dev,
				&sec_ufs_hcgc_attribute_group);
		ufs_sec_remove_sysfs_group(sec_ufs_node_dev,
				&sec_ufs_vlu_attribute_group);
#if !IS_ENABLED(CONFIG_SAMSUNG_PRODUCT_SHIP)
		ufs_sec_remove_sysfs_group(sec_ufs_phy_tune_dev,
				&sec_ufs_phy_tune_attribute_group);
#endif
	}
}

