// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2025 Samsung Electronics Co., Ltd All Rights Reserved
 */
#include <linux/ratelimit.h>

#include "vlu_private.h"

struct error_record {
	int update_cnt;
	int last_err;
};

static struct error_record error_records[VLU_CMD_MAX];

static DEFINE_SPINLOCK(error_records_lock);

/* not more than 1 message every 60s */
static DEFINE_RATELIMIT_STATE(ratelimit, 60 * HZ, 1);

static void update_error_record(int err, int cmd)
{
	error_records[cmd].last_err = -err;
	error_records[cmd].update_cnt++;
}

static void reset_error_record(int cmd)
{
	error_records[cmd].last_err = 0;
	error_records[cmd].update_cnt = 0;
}

static bool error_records_ratelimited(int cmd)
{
	/*
	 * Do ratelimit only VLU_CMD_IS_EXPANDABLE because it can generate
	 * too many normal errors like ENOSPC. 
	 */
	if (cmd != VLU_CMD_IS_EXPANDABLE)
		return false;
		
	return !__ratelimit(&ratelimit);
}

int vlu_record_error(int err, int cmd)
{
	if (cmd < 0 || cmd >= VLU_CMD_MAX) {
		pr_warn_ratelimited("%s: invalid cmd index %d\n", __func__,
				    cmd);
		return err;
	}

	if (err && !error_records_ratelimited(cmd)) {
		spin_lock(&error_records_lock);
		update_error_record(err, cmd);
		spin_unlock(&error_records_lock);
	}

	return err;
}

static ssize_t error_records_show(const struct class *class,
				  const struct class_attribute *attr, char *buf)
{
	ssize_t len = 0;

	spin_lock(&error_records_lock);
	for (int i = 0; i < VLU_CMD_MAX; i++) {
		if (len < PAGE_SIZE)
			len += scnprintf(buf + len, PAGE_SIZE - len,
					"CMD%d_LE:%d,CMD%d_ECNT:%d,",
					i, error_records[i].last_err,
					i, error_records[i].update_cnt);

		reset_error_record(i);
	}
	spin_unlock(&error_records_lock);

	if (len > 0)
		buf[len - 1] = '\n';

	return len;
}

CLASS_ATTR_RO(error_records);
