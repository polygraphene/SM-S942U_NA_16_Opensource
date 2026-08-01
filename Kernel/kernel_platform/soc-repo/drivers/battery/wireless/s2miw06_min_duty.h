/*
 * mfc_min_duty.h
 * Samsung Mobile MFC Min Duty Header
 *
 * Copyright (C) 2025 Samsung Electronics, Inc.
 *
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef __MFC_MIN_DUTY_H
#define __MFC_MIN_DUTY_H __FILE__

#include <linux/err.h>

struct device;
struct mfc_min_duty;

typedef int (*mfc_set_min_duty)(struct device *dev, unsigned int min_duty);

#define MFC_MIN_DUTY_DISABLED		(-ESRCH)
#if IS_ENABLED(CONFIG_WIRELESS_CHARGING)
struct mfc_min_duty *s2miw06_mfc_min_duty_init(struct device *dev, unsigned int default_min_duty, mfc_set_min_duty cb_func);

int s2miw06_mfc_min_duty_reset(struct mfc_min_duty *min_duty);

int s2miw06_mfc_min_duty_set_rx_connect(struct mfc_min_duty *min_duty, bool is_connected);
int s2miw06_mfc_min_duty_set(struct mfc_min_duty *min_duty, unsigned int value);

#else
static inline struct mfc_min_duty *s2miw06_mfc_min_duty_init(struct device *dev, unsigned int default_min_duty, mfc_set_min_duty cb_func)
{ return ERR_PTR(MFC_MIN_DUTY_DISABLED); }

static inline int s2miw06_mfc_min_duty_reset(struct mfc_min_duty *min_duty)
{ return MFC_MIN_DUTY_DISABLED; }

static inline int s2miw06_mfc_min_duty_set_rx_connect(struct mfc_min_duty *min_duty, bool is_connected)
{ return MFC_MIN_DUTY_DISABLED; }
static inline int s2miw06_mfc_min_duty_set(struct mfc_min_duty *min_duty, unsigned int value)
{ return MFC_MIN_DUTY_DISABLED; }

#endif

#endif /* __MFC_MIN_DUTY_H */
