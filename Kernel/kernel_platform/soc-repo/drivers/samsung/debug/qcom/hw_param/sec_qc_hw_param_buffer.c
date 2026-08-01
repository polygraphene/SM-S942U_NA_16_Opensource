/* SPDX-License-Identifier: GPL-2.0 */
/*
 * COPYRIGHT(C) 2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#include <linux/mm.h>
#include <linux/stdarg.h>
#include <linux/string.h>
#include <linux/slab.h>

#include "sec_qc_hw_param_buffer.h"

struct qc_hw_param_buffer *__qc_hw_param_buffer_alloc(void)
{
	struct qc_hw_param_buffer *buffer;

	buffer = kzalloc(sizeof(*buffer), GFP_KERNEL);
	if (!buffer)
		return ERR_PTR(ENOMEM);

	return buffer;
}

void __qc_hw_param_buffer_free(struct qc_hw_param_buffer *buffer)
{
	kvfree(buffer->str);
	kfree(buffer);
}

void __qc_hw_param_printf(struct qc_hw_param_buffer *buffer, const char *fmt,
			  ...)
{
	va_list ap;
	const char *p;
	size_t l;

	va_start(ap, fmt);
	p = kvasprintf_const(GFP_KERNEL, fmt, ap);
	va_end(ap);

	l = strlen(p);
	if (buffer->size < buffer->len + l + 1) {
		const size_t size = PAGE_ALIGN(buffer->len + l + 1);

		buffer->str = kvrealloc(buffer->str, size, GFP_KERNEL);
		if (buffer->size == 0)
			buffer->str[0] = '\0';

		buffer->size = size;
	}

	strncat(buffer->str, p, buffer->size);
	buffer->len += l;

	kfree(p);
}

static void __qc_hw_param_clean_format(char *buf, ssize_t *size,
				       ssize_t max_len)
{
	ssize_t i = 0, cnt = 0, pos = 0;

	if (!buf || *size <= 0)
		return;

	if (*size >= max_len)
		*size = max_len - 1;

	while (i < *size && buf[i]) {
		if (buf[i] == '"') {
			cnt++;
			pos = i;
		}

		if ((buf[i] < 0x20) || (buf[i] == 0x5C) || (buf[i] > 0x7E))
			buf[i] = ' ';
		i++;
	}

	if (cnt % 2) {
		if (pos == *size - 1) {
			buf[*size - 1] = '\0';
		} else {
			buf[*size - 1] = '"';
			buf[*size] = '\0';
		}
	}
}

ssize_t __qc_hw_param_strncpy(struct qc_hw_param_buffer *buffer, char *dest,
			      size_t count)
{
	if (buffer->str == NULL)
		return 0;

	__qc_hw_param_clean_format(buffer->str, &buffer->len, count);
	strncpy(dest, buffer->str, count);

	return buffer->len > count ? count : buffer->len;
}
