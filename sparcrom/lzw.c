// SPDX-License-Identifier: GPL-2.0-only
/* Sun PROM LZW packs codes least significant bit first, even across
 * dictionary resets and width changes. Codes 256 and 257 clear and stop.
 */
#include <stdlib.h>
#include <string.h>
#include "sparcrom.h"

#define MAX_OUTPUT (16 * 1024 * 1024)

u8 *sun_lzw(const u8 *src, size_t size, size_t *used, size_t *length)
{
	struct phrase {
		u32 start, len;
	} *dict;
	size_t pos = LZW_HEADER_SIZE, n = 0, cap = 4096, prev = 0;
	unsigned int width = 9, next = 258, bits = 0;
	u32 buf = 0;
	u8 *data;

	if (size < LZW_HEADER_SIZE || !lzw_header(src))
		return NULL;
	dict = malloc((1 << 14) * sizeof(*dict));
	data = malloc(cap);
	if (!dict || !data)
		goto fail;
	for (;;) {
		unsigned int code;
		size_t start = 0, len = 1;
		bool repeat;

		while (bits < width) {
			if (pos == size)
				goto fail;
			buf |= (u32) src[pos++] << bits;
			bits += 8;
		}
		code = buf & ((1U << width) - 1);
		buf >>= width;
		bits -= width;
		if (code == 257) {
			*length = n;
			*used = pos;
			free(dict);
			return data;
		}
		if (code == 256) {
			next = 258;
			width = 9;
			prev = n;
			continue;
		}
		/* A reference to the entry being built means the previous
		 * phrase followed by its own first byte. */
		repeat = code == next;
		if (code > next || (repeat && prev == n))
			goto fail;
		if (repeat) {
			start = prev;
			len = n - prev + 1;
		} else if (code >= 258) {
			start = dict[code].start;
			len = dict[code].len;
		}
		if (len > MAX_OUTPUT - n)
			goto fail;
		if (n + len > cap) {
			u8 *tmp;
			while (cap < n + len)
				cap *= 2;
			tmp = realloc(data, cap);
			if (!tmp)
				goto fail;
			data = tmp;
		}
		if (code < 256)
			data[n] = code;
		else {
			memcpy(data + n, data + start, len - repeat);
			if (repeat)
				data[n + len - 1] = data[start];
		}
		/* The output now contains the previous phrase and the
		 * first byte of the new one in consecutive positions. */
		if (prev != n && next < (1 << 14)) {
			dict[next].start = prev;
			dict[next++].len = n - prev + 1;
			if (next == (1U << width) && width < 14)
				width++;
		}
		prev = n;
		n += len;
	}
fail:
	free(data);
	free(dict);
	return NULL;
}
