// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/slab.h>

#include <linux/samsung/debug/qcom/sec_qc_dbg_partition.h>
#include <linux/samsung/debug/qcom/sec_qc_user_reset.h>

#include "sec_qc_hw_param.h"

static void
__extrt_info_report_tz_diag_info_v9_3(const struct tzdbg_t *tz_diag_info,
				      struct qc_hw_param_buffer *buffer)
{
	const struct tzdbg_log_v9_2_t *log_v9_2 =
		(struct tzdbg_log_v9_2_t *)((void *)tz_diag_info +
					    tz_diag_info->ring_off -
					    sizeof(struct tzdbg_log_pos_v9_2_t));
	const struct tzbsp_encr_info_t *encr_info =
		(struct tzbsp_encr_info_t *)((void *)tz_diag_info +
					     tz_diag_info->v9_3
						     .encr_info_for_log_off);
	const size_t logbuf_size = encr_info->chunks[1].size_to_encr ?: 512;
	size_t i;

	__qc_hw_param_printf(buffer, "\"TZDA\":\"");
	__qc_hw_param_printf(buffer, "%08X%08X",
			     cpu_to_be32(tz_diag_info->magic_num),
			     cpu_to_be32(tz_diag_info->version));
	__qc_hw_param_printf(buffer, "%08X%08X",
			     cpu_to_be32(tz_diag_info->ring_off),
			     cpu_to_be32(tz_diag_info->ring_len));
	__qc_hw_param_printf(
		buffer, "%08X%08X",
		cpu_to_be32(tz_diag_info->v9_3.encr_info_for_log_off),
		cpu_to_be32(encr_info->chunks[1].size_to_encr));

	for (i = 0; i < TZBSP_AES_256_ENCRYPTED_KEY_SIZE; i++)
		__qc_hw_param_printf(buffer, "%02X", encr_info->key[i]);

	for (i = 0; i < TZBSP_NONCE_LEN; i++)
		__qc_hw_param_printf(buffer, "%02X",
				     encr_info->chunks[1].nonce[i]);

	for (i = 0; i < TZBSP_TAG_LEN; i++)
		__qc_hw_param_printf(buffer, "%02X",
				     encr_info->chunks[1].tag[i]);

	__qc_hw_param_printf(buffer, "%08X%08X",
			     cpu_to_be32(log_v9_2->log_pos.wrap),
			     cpu_to_be32(log_v9_2->log_pos.offset));

	for (i = 0; i < logbuf_size; i++)
		__qc_hw_param_printf(buffer, "%02X", log_v9_2->log_buf[i]);

	__qc_hw_param_printf(buffer, "\"");
}

static void
__extrt_info_report_tz_diag_info_v9_2(const struct tzdbg_t *tz_diag_info,
				      struct qc_hw_param_buffer *buffer)
{
	const struct tzdbg_log_v9_2_t *log_v9_2 =
		(struct tzdbg_log_v9_2_t *)((void *)tz_diag_info +
					    tz_diag_info->ring_off -
					    sizeof(struct tzdbg_log_pos_v9_2_t));
	size_t i;

	__qc_hw_param_printf(buffer, "\"TZDA\":\"");
	__qc_hw_param_printf(buffer, "%08X%08X", tz_diag_info->magic_num,
			     tz_diag_info->version);
	__qc_hw_param_printf(buffer, "%08X%08X%08X%08X",
			     tz_diag_info->cpu_count, tz_diag_info->ring_off,
			     tz_diag_info->ring_len,
			     tz_diag_info->v9_2.num_interrupts);

	for (i = 0; i < TZBSP_AES_256_ENCRYPTED_KEY_SIZE; i++)
		__qc_hw_param_printf(buffer, "%02X", tz_diag_info->v9_2.key[i]);

	for (i = 0; i < TZBSP_NONCE_LEN; i++)
		__qc_hw_param_printf(buffer, "%02X",
				     tz_diag_info->v9_2.nonce[i]);

	for (i = 0; i < TZBSP_TAG_LEN; i++)
		__qc_hw_param_printf(buffer, "%02X", tz_diag_info->v9_2.tag[i]);

	__qc_hw_param_printf(buffer, "%08X%08X", log_v9_2->log_pos.wrap,
			     log_v9_2->log_pos.offset);

	for (i = 0; i < tz_diag_info->ring_len; i++)
		__qc_hw_param_printf(buffer, "%02X", log_v9_2->log_buf[i]);

	__qc_hw_param_printf(buffer, "\"");
}

static void
__extrt_info_report_tz_diag_info_legacy(const struct tzdbg_t *tz_diag_info,
					struct qc_hw_param_buffer *buffer)
{
	const struct tzdbg_log_t *log =
		(struct tzdbg_log_t *)((void *)tz_diag_info +
				       tz_diag_info->ring_off -
				       sizeof(struct tzdbg_log_pos_t));
	size_t i;

	__qc_hw_param_printf(buffer, "\"TZDA\":\"");
	__qc_hw_param_printf(buffer, "%08X%08X", tz_diag_info->magic_num,
			     tz_diag_info->version);
	__qc_hw_param_printf(buffer, "%08X%08X%08X%08X",
			     tz_diag_info->cpu_count, tz_diag_info->ring_off,
			     tz_diag_info->ring_len,
			     tz_diag_info->v9_2.num_interrupts);

	for (i = 0; i < TZBSP_AES_256_ENCRYPTED_KEY_SIZE; i++)
		__qc_hw_param_printf(buffer, "%02X", tz_diag_info->v9_2.key[i]);

	for (i = 0; i < TZBSP_NONCE_LEN; i++)
		__qc_hw_param_printf(buffer, "%02X",
				     tz_diag_info->v9_2.nonce[i]);

	for (i = 0; i < TZBSP_TAG_LEN; i++)
		__qc_hw_param_printf(buffer, "%02X", tz_diag_info->v9_2.tag[i]);

	__qc_hw_param_printf(buffer, "%04X%04X", log->log_pos.wrap,
			     log->log_pos.offset);

	for (i = 0; i < tz_diag_info->ring_len; i++)
		__qc_hw_param_printf(buffer, "%02X", log->log_buf[i]);

	__qc_hw_param_printf(buffer, "\"");
}

static void __extrt_info_report_tz_diag_info(const struct tzdbg_t *tz_diag_info,
					     struct qc_hw_param_buffer *buffer)
{
	/* TODO: I'll remove statements when it is not used anymore in future. */
	if (tz_diag_info->version > TZBSP_DIAG_VERSION_V9_2)
		__extrt_info_report_tz_diag_info_v9_3(tz_diag_info, buffer);
	else if (tz_diag_info->version == TZBSP_DIAG_VERSION_V9_2)
		__extrt_info_report_tz_diag_info_v9_2(tz_diag_info, buffer);
	else
		__extrt_info_report_tz_diag_info_legacy(tz_diag_info, buffer);
}

int __qc_extrt_info(struct qc_extra_info *extra_info,
		    struct qc_hw_param_buffer *buffer)
{
	struct tzdbg_t *tz_diag_info;
	ssize_t sz_reset_tzlog;
	int err = 0;

	sz_reset_tzlog = sec_qc_dbg_part_get_size(debug_index_reset_tzlog);
	if (sz_reset_tzlog <= 0) {
		err = -EINVAL;
		goto err_get_size;
	}

	tz_diag_info = kmalloc(sz_reset_tzlog, GFP_KERNEL);
	if (!tz_diag_info) {
		err = -ENOMEM;
		goto err_enomem;
	}

	if (!sec_qc_dbg_part_read(debug_index_reset_tzlog, tz_diag_info)) {
		dev_warn(extra_info->dev, "failed to read debug paritition.\n");
		err = -EACCES;
		goto err_failed_to_read;
	}

	if (tz_diag_info->magic_num != TZ_DIAG_LOG_MAGIC) {
		__qc_hw_param_printf(buffer,
				     "\"ERR\":\"tzlog magic num error\"");
		err = -EEXIST;
		goto err_invalid_maic;
	}

	if (tz_diag_info->version > TZBSP_DIAG_VERSION_V9_2) {
		struct tzbsp_encr_info_t *encr_info =
			(struct tzbsp_encr_info_t
				 *)((void *)tz_diag_info +
				    tz_diag_info->v9_3.encr_info_for_log_off);
		if (encr_info->chunks[1].size_to_encr > 0x200) { /* 512 byte */
			__qc_hw_param_printf(buffer,
					     "\"ERR\":\"tzlog size over\"");
			err = -ERANGE;
			goto err_size_over;
		}
	} else {
		if (tz_diag_info->ring_len > 0x200) { /* 512 byte */
			__qc_hw_param_printf(buffer,
					     "\"ERR\":\"tzlog size over\"");
			err = -ERANGE;
			goto err_size_over;
		}
	}

	__extrt_info_report_tz_diag_info(tz_diag_info, buffer);

err_size_over:
err_invalid_maic:
err_failed_to_read:
	kfree(tz_diag_info);
err_enomem:
err_get_size:
	return err;
}

static ssize_t extrt_info_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	struct qc_hw_param_drvdata *drvdata = dev_get_drvdata(dev);
	struct qc_extra_info *extra_info = &drvdata->extra_info;
	unsigned int reset_reason;
	struct qc_hw_param_buffer *buffer;
	ssize_t size;
	int err;

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer))
		return PTR_ERR(buffer);

	reset_reason = sec_qc_reset_reason_get();
	if (!__qc_hw_param_is_valid_reset_reason(reset_reason))
		goto err_invalid_reset_reason;

	__extra_info_report_reset_reason(reset_reason, buffer);

	err = __qc_extrt_info(extra_info, buffer);
	if (err != 0)
		dev_warn(dev, "extrt_info - error (%d)\n", err);

err_invalid_reset_reason:
	size = __qc_hw_param_strncpy(buffer, buf, SPECIAL_LEN_STR);
	__qc_hw_param_buffer_free(buffer);
	return size;
}
DEVICE_ATTR_RO(extrt_info);
