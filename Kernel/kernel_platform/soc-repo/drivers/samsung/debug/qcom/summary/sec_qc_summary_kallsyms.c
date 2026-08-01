// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2023-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/device.h>
#include <linux/kallsyms.h>
#include <linux/kernel.h>

#include "drivers/android/debug_kinfo.h"

#include "sec_qc_summary.h"

/* NOTE: copy of 'kallsyms_expand_symbol' */
static unsigned int
__kallsyms_expand_symbol(const struct qc_summary_kallsyms *kallsyms,
			 unsigned int off, char *result, size_t maxlen)
{
	int len, skipped_first = 0;
	const char *tptr;
	const u8 *data;

	/* Get the compressed symbol length from the first symbol byte. */
	data = &kallsyms->names[off];
	len = *data;
	data++;
	off++;

	/* If MSB is 1, it is a "big" symbol, so needs an additional byte. */
	if ((len & 0x80) != 0) {
		len = (len & 0x7F) | (*data << 7);
		data++;
		off++;
	}

	/*
	 * Update the offset to return the offset for the next symbol on
	 * the compressed stream.
	 */
	off += len;

	/*
	 * For every byte on the compressed symbol data, copy the table
	 * entry for that byte.
	 */
	while (len) {
		tptr = &kallsyms->token_table[kallsyms->token_index[*data]];
		data++;
		len--;

		while (*tptr) {
			if (skipped_first) {
				if (maxlen <= 1)
					goto tail;
				*result = *tptr;
				result++;
				maxlen--;
			} else
				skipped_first = 1;
			tptr++;
		}
	}

tail:
	if (maxlen)
		*result = '\0';

	/* Return to offset to the next symbol. */
	return off;
}

/* NOTE: copy of 'kallsyms_sym_address' */
static unsigned long
__kallsyms_sym_address(const struct qc_summary_kallsyms *kallsyms, int idx)
{
	/* values are unsigned offsets if --absolute-percpu is not in effect */
	if (!IS_ENABLED(CONFIG_KALLSYMS_ABSOLUTE_PERCPU))
		return kallsyms->relative_base + (u32)kallsyms->offsets[idx];

	/* ...otherwise, positive offsets are absolute values */
	if (kallsyms->offsets[idx] >= 0)
		return kallsyms->offsets[idx];

	/* ...and negative offsets are relative to kallsyms->relative_base - 1 */
	return kallsyms->relative_base - 1 - kallsyms->offsets[idx];
}

/* NOTE: copy of 'get_symbol_seq' */
static unsigned int __get_symbol_seq(const struct qc_summary_kallsyms *kallsyms,
				     int index)
{
	unsigned int i, seq = 0;

	for (i = 0; i < 3; i++)
		seq = (seq << 8) | kallsyms->seqs_of_names[3 * index + i];

	return seq;
}

/* NOTE: copy of 'get_symbol_offset' */
static unsigned int
__get_symbol_offset(const struct qc_summary_kallsyms *kallsyms,
		    unsigned long pos)
{
	const u8 *name;
	int i, len;

	/*
	 * Use the closest marker we have. We have markers every 256 positions,
	 * so that should be close enough.
	 */
	name = &kallsyms->names[kallsyms->markers[pos >> 8]];

	/*
	 * Sequentially scan all the symbols up to the point we're searching
	 * for. Every symbol is stored in a [<len>][<len> bytes of data] format,
	 * so we just need to add the len to the current pointer for every
	 * symbol we wish to skip.
	 */
	for (i = 0; i < (pos & 0xFF); i++) {
		len = *name;

		/*
		 * If MSB is 1, it is a "big" symbol, so we need to look into
		 * the next byte (and skip it, too).
		 */
		if ((len & 0x80) != 0)
			len = ((len & 0x7F) | (name[1] << 7)) + 1;

		name = name + len + 1;
	}

	return name - kallsyms->names;
}

/* NOTE: copy of 'kallsyms_lookup_names' */
static unsigned long
__kallsyms_lookup_names(const struct qc_summary_kallsyms *kallsyms,
			const char *name, unsigned int *start,
			unsigned int *end)
{
	int ret;
	int low, mid, high;
	unsigned int seq, off;
	char namebuf[KSYM_NAME_LEN];

	low = 0;
	high = kallsyms->num_syms - 1;

	while (low <= high) {
		mid = low + (high - low) / 2;
		seq = __get_symbol_seq(kallsyms, mid);
		off = __get_symbol_offset(kallsyms, seq);
		__kallsyms_expand_symbol(kallsyms, off, namebuf,
					 ARRAY_SIZE(namebuf));
		ret = strcmp(name, namebuf);
		if (ret > 0)
			low = mid + 1;
		else if (ret < 0)
			high = mid - 1;
		else
			break;
	}

	if (low > high)
		return -ESRCH;

	low = mid;
	while (low) {
		seq = __get_symbol_seq(kallsyms, low - 1);
		off = __get_symbol_offset(kallsyms, seq);
		__kallsyms_expand_symbol(kallsyms, off, namebuf,
					 ARRAY_SIZE(namebuf));
		if (strcmp(name, namebuf))
			break;
		low--;
	}
	*start = low;

	if (end) {
		high = mid;
		while (high < kallsyms->num_syms - 1) {
			seq = __get_symbol_seq(kallsyms, high + 1);
			off = __get_symbol_offset(kallsyms, seq);
			__kallsyms_expand_symbol(kallsyms, off, namebuf,
						 ARRAY_SIZE(namebuf));
			if (strcmp(name, namebuf))
				break;
			high++;
		}
		*end = high;
	}

	return 0;
}

/* NOTE: copy of 'kallsyms_lookup_name' */
unsigned long __kallsyms_lookup_name(const struct qc_summary_kallsyms *kallsyms,
				     const char *name)
{
	int ret;
	unsigned int i;

	/* Skip the search for empty string. */
	if (!*name)
		return 0;

	ret = __kallsyms_lookup_names(kallsyms, name, &i, NULL);
	if (!ret)
		return __kallsyms_sym_address(kallsyms,
					      __get_symbol_seq(kallsyms, i));

	return 0;
}

static inline int __kallsyms_init(struct qc_summary_drvdata *drvdata)
{
	struct qc_summary_kallsyms *kallsyms = &drvdata->kallsyms;
	const struct kernel_all_info *all_kinfo =
		drvdata->debug_kinfo_rmem->priv;
	const struct kernel_info *kinfo = &(all_kinfo->info);

	if (!kinfo->enabled_all)
		return 0;

	kallsyms->addresses = 0x0;
	kallsyms->relative_base = __phys_to_kimg(kinfo->_relative_pa);
	kallsyms->offsets = (int *)__phys_to_kimg(kinfo->_offsets_pa);

	kallsyms->names = (u8 *)__phys_to_kimg(kinfo->_names_pa);
	kallsyms->num_syms = kinfo->num_syms;
	kallsyms->token_table = (char *)__phys_to_kimg(kinfo->_token_table_pa);
	kallsyms->token_index = (u16 *)__phys_to_kimg(kinfo->_token_index_pa);
	kallsyms->markers = (unsigned int *)__phys_to_kimg(kinfo->_markers_pa);
	kallsyms->seqs_of_names =
		(u8 *)__phys_to_kimg(kinfo->_seqs_of_names_pa);

	return 0;
}

int __qc_summary_kallsyms_init(struct builder *bd)
{
	struct qc_summary_drvdata *drvdata =
		container_of(bd, struct qc_summary_drvdata, bd);

	if (!IS_ENABLED(CONFIG_ANDROID_DEBUG_KINFO))
		return 0;

	if (IS_BUILTIN(CONFIG_SEC_QC_SUMMARY))
		return 0;

	return __kallsyms_init(drvdata);
}

/* TODO: DO NOT EXPORT THIS FUNCTION!!! */
unsigned long
__qc_summary_kallsyms_lookup_name(struct qc_summary_drvdata *drvdata,
				  const char *name)
{
	const struct qc_summary_kallsyms *kallsyms = &drvdata->kallsyms;
	unsigned long addr;

	if (!IS_ENABLED(CONFIG_ANDROID_DEBUG_KINFO))
		return 0;

	if (IS_BUILTIN(CONFIG_SEC_QC_SUMMARY))
		return kallsyms_lookup_name(name);

	addr = __kallsyms_lookup_name(kallsyms, name);

	return addr;
}
