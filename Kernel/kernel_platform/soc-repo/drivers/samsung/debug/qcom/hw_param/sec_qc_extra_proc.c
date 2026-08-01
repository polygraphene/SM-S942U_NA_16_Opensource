// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2014-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include "sec_qc_hw_param.h"

void __extra_info_report_reset_reason(unsigned int reset_reason,
				      struct qc_hw_param_buffer *buffer)
{
	const char *reset_reason_str;
	int reset_write_cnt;

	reset_reason_str = sec_qc_reset_reason_to_str(reset_reason);
	reset_write_cnt = sec_qc_get_reset_write_cnt();

	__qc_hw_param_printf(buffer, "\"RR\":\"%s\",", reset_reason_str);
	__qc_hw_param_printf(buffer, "\"RWC\":\"%d\",", reset_write_cnt);
}

static int sec_extra_info_open(struct inode *inode, struct file *file)
{
	struct qc_extra_info *extra_info = pde_data(inode);
	unsigned int reset_reason;
	struct qc_hw_param_buffer *buffer;
	int err = 0;
	int (*extra_info_fn[])(struct qc_extra_info * extra_info,
			       struct qc_hw_param_buffer * buffer) = {
		__qc_extra_info, //
		__qc_extrb_info, //
		__qc_extrc_info, //
		__qc_extrm_info, //
		__qc_extrt_info, //
	};
	size_t i;

	reset_reason = sec_qc_reset_reason_get();
	if (!__qc_hw_param_is_valid_reset_reason(reset_reason))
		goto err_invalid_reset_reason;

	mutex_lock(&extra_info->lock);

	if (extra_info->ref_cnt) {
		extra_info->ref_cnt++;
		goto already_built;
	}

	buffer = __qc_hw_param_buffer_alloc();
	if (IS_ERR_OR_NULL(buffer)) {
		err = PTR_ERR(buffer);
		goto err_failed_to_alloc_buffer;
	}

	__extra_info_report_reset_reason(reset_reason, buffer);

	for (i = 0; i < ARRAY_SIZE(extra_info_fn); i++) {
		err = extra_info_fn[i](extra_info, buffer);
		if (err != 0) {
			dev_warn(extra_info->dev, "%pS (%d)\n",
				 extra_info_fn[i], err);
		}

		__qc_hw_param_printf(buffer, ",");
	}

	/* remove the last ',' character */
	buffer->str[--buffer->len] = '\0';

	extra_info->buffer = buffer;

	mutex_unlock(&extra_info->lock);
	return 0;

err_failed_to_alloc_buffer:
already_built:
	mutex_unlock(&extra_info->lock);
err_invalid_reset_reason:
	return err;
}

static ssize_t sec_extra_info_read(struct file *file, char __user *buf,
				   size_t len, loff_t *offset)
{
	struct qc_extra_info *extra_info = pde_data(file_inode(file));
	struct qc_hw_param_buffer *buffer = extra_info->buffer;
	loff_t pos = *offset;
	ssize_t count;

	if (buffer == NULL)
		return 0;

	if (pos >= buffer->len) {
		pr_warn("pos %lld, len %zu\n", pos, buffer->len);
		return 0;
	}

	count = min(len, (size_t)(buffer->len - pos));
	if (copy_to_user(buf, buffer->str + pos, count))
		return -EFAULT;

	*offset += count;

	return count;
}

static loff_t sec_extra_info_lseek(struct file *file, loff_t off, int whence)
{
	struct qc_extra_info *extra_info = pde_data(file_inode(file));
	struct qc_hw_param_buffer *buffer = extra_info->buffer;

	if (buffer == NULL)
		return 0;

	return fixed_size_llseek(file, off, whence, buffer->len);
}

static int sec_extra_info_release(struct inode *inode, struct file *file)
{
	struct qc_extra_info *extra_info = pde_data(inode);
	struct qc_hw_param_buffer *buffer = extra_info->buffer;

	mutex_lock(&extra_info->lock);

	extra_info->ref_cnt--;
	if (extra_info->ref_cnt)
		goto still_used;

	__qc_hw_param_buffer_free(buffer);

still_used:
	mutex_unlock(&extra_info->lock);

	return 0;
}

static const struct proc_ops extra_info_pops = {
	.proc_open = sec_extra_info_open,
	.proc_read = sec_extra_info_read,
	.proc_lseek = sec_extra_info_lseek,
	.proc_release = sec_extra_info_release,
};

int __extra_info_procfs_create(struct builder *bd)
{
	struct qc_hw_param_drvdata *drvdata =
		container_of(bd, struct qc_hw_param_drvdata, bd);
	struct device *dev = bd->dev;
	struct qc_extra_info *extra_info = &drvdata->extra_info;

	extra_info->proc = proc_create_data("extra_info", 0444, NULL,
					    &extra_info_pops, extra_info);
	if (!extra_info->proc) {
		dev_warn(dev, "failed to create proc entry.\n");
		return -ENODEV;
	}

	extra_info->dev = dev;
	mutex_init(&extra_info->lock);

	return 0;
}

void __extra_info_procfs_remove(struct builder *bd)
{
	struct qc_hw_param_drvdata *drvdata =
		container_of(bd, struct qc_hw_param_drvdata, bd);
	struct qc_extra_info *extra_info = &drvdata->extra_info;

	proc_remove(extra_info->proc);
	mutex_destroy(&extra_info->lock);
}
