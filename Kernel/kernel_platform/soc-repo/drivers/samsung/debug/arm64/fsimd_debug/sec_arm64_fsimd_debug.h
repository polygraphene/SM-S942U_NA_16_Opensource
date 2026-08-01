/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2019-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#ifndef __INTERNAL_SEC_ARM64_FSIMD_DEBUG_H__
#define __INTERNAL_SEC_ARM64_FSIMD_DEBUG_H__

#include <asm/fpsimd.h>

extern void __sec_fpsimd_save_state(struct user_fpsimd_state *state);

#endif /* __INTERNAL_SEC_ARM64_FSIMD_DEBUG_H__ */
