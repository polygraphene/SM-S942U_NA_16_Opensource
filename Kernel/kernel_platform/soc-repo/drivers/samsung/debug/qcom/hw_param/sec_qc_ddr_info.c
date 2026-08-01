// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/kernel.h>

#include <linux/samsung/debug/qcom/sec_qc_smem.h>

#include "sec_qc_hw_param.h"

#define for_each_dq(dq, max_dq) for (dq = 0; dq < max_dq; dq++)

#define for_each_cs(cs, max_cs) for (cs = 0; cs < max_cs; cs++)

#define for_each_cs_dq(cs, max_cs, dq, max_dq) \
	for_each_cs(cs, max_cs) for_each_dq(dq, max_dq)

#define for_each_ch(ch, max_ch) for (ch = 0; ch < max_ch; ch++)

#define for_each_ch_dq(ch, max_ch, dq, max_dq) \
	for_each_ch(ch, max_ch) for_each_dq(dq, max_dq)

#define for_each_ch_cs(ch, max_ch, cs, max_cs) \
	for_each_ch(ch, max_ch) for_each_cs(cs, max_cs)

#define for_each_ch_cs_dq(ch, max_ch, cs, max_cs, dq, max_dq) \
	for_each_ch(ch, max_ch) for_each_cs_dq(cs, max_cs, dq, max_dq)

static void __ddr_info_report_header(struct qc_hw_param_buffer *buffer)
{
	union {
		uint32_t raw;
		struct {
			uint32_t lv2 : 16;
			uint32_t lv1 : 8;
			uint32_t lv0 : 8;
		};
	} dsf;

	dsf.raw = sec_qc_smem_lpddr_get_DSF_version();

	__qc_hw_param_printf(buffer, "\"DDRV\":\"%s\",",
			     sec_qc_smem_lpddr_get_vendor_name());
	__qc_hw_param_printf(buffer, "\"DSF\":\"%u.%u.%u\",", dsf.lv0, dsf.lv1,
			     dsf.lv2);
}

static ssize_t ddr_info_show(struct device *dev, struct device_attribute *attr,
			     char *buf)
{
	size_t ch, cs, dq;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	__ddr_info_report_header(buffer);

	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"RW_%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_rcw_tDQSCK(ch, cs, dq));
		__qc_hw_param_printf(
			buffer, "\"WC_%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_wr_coarseCDC(ch, cs, dq));
		__qc_hw_param_printf(
			buffer, "\"WF_%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_wr_fineCDC(ch, cs, dq));
	}

	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

	size = __qc_hw_param_strncpy(buffer, buf, DEFAULT_LEN_STR);
	__qc_hw_param_buffer_free(buffer);

	return size;
}
DEVICE_ATTR_RO(ddr_info);

static void __ddr_info_report_revision(struct qc_hw_param_buffer *buffer)
{
	__qc_hw_param_printf(buffer, "\"REV1\":\"%02x\",",
			     sec_qc_smem_lpddr_get_revision_id1());
	__qc_hw_param_printf(buffer, "\"REV2\":\"%02x\",",
			     sec_qc_smem_lpddr_get_revision_id2());
	__qc_hw_param_printf(buffer, "\"SIZE\":\"%02x\",",
			     sec_qc_smem_lpddr_get_total_density());
}

static void __ddr_info_report_eye_rd_info(struct qc_hw_param_buffer *buffer)
{
	size_t ch, cs, dq;

	__qc_hw_param_printf(buffer, "\"CNT\":\"%d\",",
			     sec_qc_smem_lpddr_get_small_eye_detected());

	__qc_hw_param_printf(buffer, "\"rd_width\":\"R1\",");
	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"RW%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_rd_pr_width(ch, cs, dq));
	}

	__qc_hw_param_printf(buffer, "\"rd_height\":\"R2\",");
	for_each_ch_cs(ch, NUM_CH, cs, NUM_CS)
	{
		__qc_hw_param_printf(
			buffer, "\"RH%zu_%zu_x\":\"%d\",", ch, cs,
			sec_qc_smem_lpddr_get_rd_min_eye_height(ch, cs));
	}

	__qc_hw_param_printf(buffer, "\"rd_vref\":\"Rx\",");
	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"RV%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_rd_best_vref(ch, cs, dq));
	}
}

static ssize_t eye_rd_info_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	struct qc_hw_param_buffer *buffer;
	ssize_t size;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	__ddr_info_report_header(buffer);
	__ddr_info_report_revision(buffer);

	if (!qc_hw_param->use_ddr_eye_info)
		goto early_exit_no_eye_info;

	__ddr_info_report_eye_rd_info(buffer);

early_exit_no_eye_info:
	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

	size = __qc_hw_param_strncpy(buffer, buf, DEFAULT_LEN_STR);
	__qc_hw_param_buffer_free(buffer);

	return size;
}
DEVICE_ATTR_RO(eye_rd_info);

/* TODO: only for 'use_ddr_eye_info' */
static ssize_t eye_dcc_info_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	size_t ch, cs, dq;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	__qc_hw_param_printf(buffer, "\"dqs_dcc\":\"D3\",");
	for_each_ch_dq(ch, NUM_CH, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(buffer, "\"DS%zu_x_%zu\":\"%d\",", ch, dq,
				     sec_qc_smem_lpddr_get_dqs_dcc_adj(ch, dq));
	}

	__qc_hw_param_printf(buffer, "\"dq_dcc\":\"D5\",");
	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"DQ%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_dq_dcc_abs(ch, cs, dq));
	}

	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

	size = __qc_hw_param_strncpy(buffer, buf, DEFAULT_LEN_STR);
	__qc_hw_param_buffer_free(buffer);

	return size;
}
DEVICE_ATTR_RO(eye_dcc_info);

/* TODO: only for 'use_ddr_eye_info' */
static ssize_t eye_wr1_info_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	size_t ch, cs, dq;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	__qc_hw_param_printf(buffer, "\"wr_width\":\"W1\",");
	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"WW%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_wr_pr_width(ch, cs, dq));
	}

	__qc_hw_param_printf(buffer, "\"wr_height\":\"W2\",");
	for_each_ch_cs(ch, NUM_CH, cs, NUM_CS)
	{
		__qc_hw_param_printf(
			buffer, "\"WH%zu_%zu_x\":\"%d\",", ch, cs,
			sec_qc_smem_lpddr_get_wr_min_eye_height(ch, cs));
	}

	__qc_hw_param_printf(buffer, "\"wr_vref\":\"Wx\",");
	for_each_ch_cs(ch, NUM_CH, cs, NUM_CS)
	{
		__qc_hw_param_printf(buffer, "\"WV%zu_%zu_x\":\"%d\",", ch, cs,
				     sec_qc_smem_lpddr_get_wr_best_vref(ch,
									cs));
	}

	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

	size = __qc_hw_param_strncpy(buffer, buf, DEFAULT_LEN_STR);
	__qc_hw_param_buffer_free(buffer);

	return size;
}
DEVICE_ATTR_RO(eye_wr1_info);

/* TODO: only for 'use_ddr_eye_info' */
static ssize_t eye_wr2_info_show(struct device *dev,
				 struct device_attribute *attr, char *buf)
{
	size_t ch, cs, dq;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	__qc_hw_param_printf(buffer, "\"wr_topw\":\"W4\",");
	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"WT%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_wr_vmax_to_vmid(ch, cs, dq));
	}

	__qc_hw_param_printf(buffer, "\"wr_botw\":\"W4\",");
	for_each_ch_cs_dq(ch, NUM_CH, cs, NUM_CS, dq, NUM_DQ_PCH)
	{
		__qc_hw_param_printf(
			buffer, "\"WB%zu_%zu_%zu\":\"%d\",", ch, cs, dq,
			sec_qc_smem_lpddr_get_wr_vmid_to_vmin(ch, cs, dq));
	}

	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

	size = __qc_hw_param_strncpy(buffer, buf, DEFAULT_LEN_STR);
	__qc_hw_param_buffer_free(buffer);

	return size;
}
DEVICE_ATTR_RO(eye_wr2_info);
