/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#include <linux/linkage.h>

#include <asm/fpsimdmacros.h>

	.text

// inlined from arch/arm64/kernel/entry-fpsimd.S
SYM_FUNC_START(__sec_fpsimd_save_state)
	fpsimd_save x0, 8
	ret
SYM_FUNC_END(__sec_fpsimd_save_state)
