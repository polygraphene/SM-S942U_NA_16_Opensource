// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/kernel.h>
#include <linux/mm.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#include <linux/samsung/debug/qcom/sec_qc_dbg_partition.h>

#include "sec_qc_user_reset.h"

static int  __reset_soccp_prepare_reset_header(struct qc_user_reset_proc *reset_soccp)
{
        struct debug_reset_header *reset_header;
        ssize_t len;
        int ret;

        reset_header = sec_qc_user_reset_get_reset_header();
        if (IS_ERR_OR_NULL(reset_header)) {
                ret = -ENOENT;
                goto err_no_reset_header;
        }

        if (reset_header->stored_soccp == 0) {
                pr_warn("soccp dump was not saved\n");
                ret = -EINVAL;
                goto err_no_data;
        }

        len = sec_qc_dbg_part_get_size(debug_index_reset_soccp);
        if (len <= 0) {
                ret = -ENODEV;
                goto err_invalid_part_size;
        }

        reset_soccp->reset_header = reset_header;
        reset_soccp->len = len;

        return 0;

err_invalid_part_size:
err_no_data:
        kvfree(reset_header);
err_no_reset_header:
        return ret;
}

static void __reset_soccp_release_reset_header(struct qc_user_reset_proc *reset_soccp)
{
        struct debug_reset_header *reset_header = reset_soccp->reset_header;

        __qc_user_reset_set_reset_header(reset_header);
        kvfree(reset_header);

        reset_soccp->reset_header = NULL;
}

static int __reset_soccp_prepare_buf(struct qc_user_reset_proc *reset_soccp)
{
	char *buf;
	int ret = 0;
	ssize_t size;

	size = sec_qc_dbg_part_get_size(debug_index_reset_soccp);
	if (size <= 0) {
		pr_err("failed to get soccp size\n");
		ret = -EINVAL;
		goto err_get_size;
	}

	buf = kvmalloc(size, GFP_KERNEL);
	if (!buf) {
		pr_err("failed to alloc buf\n");
		ret = -ENOMEM;
		goto err_nomem;
	}

	if (!sec_qc_dbg_part_read(debug_index_reset_soccp, buf)) {
		pr_err("failed to read index_soccp\n");
		ret = -ENXIO;
		goto failed_to_read;
	}

	reset_soccp->buf = buf;

	return 0;

failed_to_read:
	kvfree(buf);
err_nomem:
err_get_size:
	return ret;
}

static void __reset_soccp_release_buf(struct qc_user_reset_proc *reset_soccp)
{
	kvfree(reset_soccp->buf);
	reset_soccp->buf = NULL;
}

static int sec_qc_reset_soccp_proc_open(struct inode *inode, struct file *file)
{
	struct qc_user_reset_proc *reset_soccp = pde_data(inode);
	int err = 0;

	mutex_lock(&reset_soccp->lock);

	if (reset_soccp->ref_cnt) {
		reset_soccp->ref_cnt++;
		goto already_cached;
	}

	err = __reset_soccp_prepare_reset_header(reset_soccp);
        if (err) {
                pr_warn("failed to load reset_header (%d)\n", err);
                goto err_reset_header;
        }


	err = __reset_soccp_prepare_buf(reset_soccp);
	if (err) {
		pr_err("failed to load to buffer (%d)\n", err);
		goto err_buf;
	}

	reset_soccp->ref_cnt++;

	mutex_unlock(&reset_soccp->lock);

	return 0;

err_buf:
	__reset_soccp_release_reset_header(reset_soccp);
err_reset_header:
already_cached:
	mutex_unlock(&reset_soccp->lock);
	return err;
}

static ssize_t sec_qc_reset_soccp_proc_read(struct file *file, char __user *buf,
					    size_t nbytes, loff_t *ppos)
{
	struct qc_user_reset_proc *reset_soccp = pde_data(file_inode(file));
	loff_t pos = *ppos;

	if (pos < 0 || pos > reset_soccp->len)
		return 0;

	nbytes = min_t(size_t, nbytes, reset_soccp->len - pos);
	if (copy_to_user(buf, &reset_soccp->buf[pos], nbytes))
		return -EFAULT;

	*ppos += nbytes;

	return nbytes;
}

static loff_t sec_qc_reset_soccp_proc_lseek(struct file *file, loff_t off,
					    int whence)
{
	struct qc_user_reset_proc *reset_soccp = pde_data(file_inode(file));

	return fixed_size_llseek(file, off, whence, reset_soccp->len);
}

static int sec_qc_reset_soccp_proc_release(struct inode *inode,
					   struct file *file)
{
	struct qc_user_reset_proc *reset_soccp = pde_data(inode);

	mutex_lock(&reset_soccp->lock);

	reset_soccp->ref_cnt--;
	if (reset_soccp->ref_cnt)
		goto still_used;

	reset_soccp->len = 0;
	__reset_soccp_release_buf(reset_soccp);
	__reset_soccp_release_reset_header(reset_soccp);

still_used:
	mutex_unlock(&reset_soccp->lock);

	return 0;
}

static const struct proc_ops reset_soccp_pops = {
	.proc_open = sec_qc_reset_soccp_proc_open,
	.proc_read = sec_qc_reset_soccp_proc_read,
	.proc_lseek = sec_qc_reset_soccp_proc_lseek,
	.proc_release = sec_qc_reset_soccp_proc_release,
};

int __qc_reset_soccp_init(struct builder *bd)
{
	struct qc_user_reset_drvdata *drvdata =
		container_of(bd, struct qc_user_reset_drvdata, bd);
	struct qc_user_reset_proc *reset_soccp = &drvdata->reset_soccp;
	const char *node_name = "reset_soccp";

	mutex_init(&reset_soccp->lock);

	reset_soccp->proc = proc_create_data(node_name, 0444, NULL,
					     &reset_soccp_pops, reset_soccp);
	if (!reset_soccp->proc) {
		dev_err(drvdata->bd.dev, "failed create procfs node (%s)\n",
			node_name);
		return -ENODEV;
	}

	return 0;
}

void __qc_reset_soccp_exit(struct builder *bd)
{
	struct qc_user_reset_drvdata *drvdata =
		container_of(bd, struct qc_user_reset_drvdata, bd);
	struct qc_user_reset_proc *reset_soccp = &drvdata->reset_soccp;

	proc_remove(reset_soccp->proc);
	mutex_destroy(&reset_soccp->lock);
}
