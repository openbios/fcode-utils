/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef SPARCROM_H
#define SPARCROM_H

#include <stdio.h>
#include "types.h"

#define OBMD_MAGIC	  "OBMD"
#define OBMD_MAGIC_SIZE	  (sizeof(OBMD_MAGIC) - 1)
#define LZW_HEADER_SIZE	  3
#define SPARC_WORD_SIZE	  4
#define SPARC_BA_ANNUL_HI 0x3080 /* high halfword of the kernel entry branch */

/* A word's name and flag byte precede the link to the previous word. */
#define NAME_PRESENT	 0x80
#define NAME_LENGTH_MASK 0x1f
#define NAME_SIZE	 (NAME_LENGTH_MASK + 1)

/* Each dispatch bank has one execution token and one flag bit per FCode. */
#define BANK_ENTRIES	256
#define BANK_FLAGS_SIZE (BANK_ENTRIES / 8)
#define BASE_BANKS	3
#define UNUSED_SLOT	1 /* first unassigned entry points to ferror */

#define FCODE_HEADER_SIZE 8
#define FCODE_NAME_OFFSET 2 /* opcode and length byte before a counted name */

#define FC_END0		 0x000
#define FC_LIT		 0x010
#define FC_TICK		 0x011
#define FC_STRING	 0x012
#define FC_PLUS_STORE	 0x06c
#define FC_STORE	 0x072
#define FC_ZERO		 0x0a5
#define FC_ONE		 0x0a6
#define FC_NAMED_TOKEN	 0x0b6
#define FC_SEMICOLON	 0x0c2
#define FC_EXT_TOKEN	 0x0ca
#define FC_SET_TOKEN	 0x0db
#define FC_START0	 0x0f0
#define FC_START1	 0x0f1
#define FC_START4	 0x0f3
#define FC_VERSION1	 0x0fd
#define FC_END1		 0x0ff
#define FC_PROPERTY	 0x110
#define FC_ENCODE_STRING 0x114
#define FC_DEVICE_NAME	 0x201

static inline bool name_bytes(const u8 *p, size_t n)
{
	if (!n || n >= NAME_SIZE)
		return false;
	while (n--) {
		if (*p < '!' || *p > '~')
			return false;
		p++;
	}
	return true;
}

static inline u16 get16(const u8 *p)
{
	return (p[0] << 8) | p[1];
}

static inline u32 get32(const u8 *p)
{
	return ((u32) get16(p) << 16) | get16(p + 2);
}

static inline bool lzw_header(const u8 *p)
{
	return p[0] == 0x1f && p[1] == 0x9e && p[2] == 14;
}

u8 *sun_lzw(const u8 *src, size_t size, size_t *used, size_t *length);
FILE *output(const char *name);
void finish(FILE *f);
void part(const u8 *data, size_t offset, size_t length, const char *name);
size_t fcode_length(const u8 *data, size_t available);
int obmd(const u8 *data, size_t size);

#endif
