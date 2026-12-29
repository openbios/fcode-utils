// SPDX-License-Identifier: GPL-2.0-only
/* OpenBoot 3.x and 4.x drop-ins. All offsets in a compiled dictionary
 * are 32-bit byte offsets from the start of the expanded kernel.
 */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "sparcrom.h"

/* Byte offsets in the OBMD and COMP headers. */
#define OBMD_HEADER_SIZE   32
#define OBMD_LENGTH_OFFSET 4
#define OBMD_NAME_OFFSET   16
#define OBMD_NAME_SIZE	   16
#define OBP_VERSION_OFFSET 28
#define COMP_MAGIC	   "COMP"
#define COMP_HEADER_SIZE   16
#define COMP_LENGTH_OFFSET 12

#define XT_SIZE		  sizeof(u32)
#define NAME_FLAGS_OFFSET (XT_SIZE + 1)
#define BANK_COUNT	  8
#define BANK_SIZE	  (BANK_ENTRIES * XT_SIZE)
#define BANK_STRIDE	  (BANK_SIZE + BANK_FLAGS_SIZE)
#define DIRECTORY_SIZE	  (BANK_COUNT * XT_SIZE)
#define FCODE_LIMIT	  (BANK_COUNT * BANK_ENTRIES)
#define FIRST_PRIVATE	  0x600
#define PRIVATE_COUNT	  (FCODE_LIMIT - FIRST_PRIVATE)

struct image {
	unsigned int kernels, programs;
	bool partial;
	char common[PRIVATE_COUNT][NAME_SIZE];
	char diag[PRIVATE_COUNT][NAME_SIZE];
	FILE *streams;
};

static bool word(const u8 *data, size_t size, size_t xt, char *name)
{
	size_t n;

	if (xt <= NAME_FLAGS_OFFSET || xt > size || size - xt < XT_SIZE || xt % XT_SIZE ||
	    !(data[xt - NAME_FLAGS_OFFSET] & NAME_PRESENT))
		return false;
	n = data[xt - NAME_FLAGS_OFFSET] & NAME_LENGTH_MASK;
	if (n > xt - NAME_FLAGS_OFFSET || !name_bytes(data + xt - NAME_FLAGS_OFFSET - n, n))
		return false;
	memcpy(name, data + xt - NAME_FLAGS_OFFSET - n, n);
	name[n] = 0;
	return true;
}

/* Quote Forth names such as ." in the tab-separated dictionary. */
static void write_word(FILE *f, size_t xt, size_t prev, const char *name)
{
	fprintf(f, "0x%zx\t0x%zx\t", xt, prev);
	if (strchr(name, '"')) {
		fputc('"', f);
		while (*name) {
			if (*name == '"')
				fputc('"', f);
			fputc(*name++, f);
		}
		fputc('"', f);
	} else
		fputs(name, f);
	fputc('\n', f);
}

static void dictionary(const u8 *data, size_t size, const char *file)
{
	enum { HEADER = 1, LINKED = 2 };
	u8 *state = calloc(size / XT_SIZE + 1, 1);
	size_t xt, prev;
	unsigned int count = 0;
	char name[NAME_SIZE];
	FILE *f = output(file);

	if (!state) {
		perror("sparcrom");
		exit(1);
	}
	for (xt = 2 * XT_SIZE; xt + XT_SIZE <= size; xt += XT_SIZE) {
		prev = get32(data + xt - XT_SIZE);
		if (prev >= xt || prev % XT_SIZE || !word(data, size, xt, name))
			continue;
		state[xt / XT_SIZE] = HEADER;
		if (state[prev / XT_SIZE])
			state[prev / XT_SIZE] = LINKED;
	}
	if (f)
		fprintf(f, "xt\tprevious\tname\n");
	for (xt = 2 * XT_SIZE; xt + XT_SIZE <= size; xt += XT_SIZE) {
		if (!state[xt / XT_SIZE])
			continue;
		prev = get32(data + xt - XT_SIZE);
		if (state[xt / XT_SIZE] != LINKED && !state[prev / XT_SIZE])
			continue;
		if (f && word(data, size, xt, name))
			write_word(f, xt, prev, name);
		count++;
	}
	free(state);
	finish(f);
	printf("%u linked dictionary names\n", count);
}

/* Each bank contains 256 execution tokens followed by 32 flag bytes.
 * Check known entries before following the optional high banks. */
static bool tables(struct image *img, const u8 *data, size_t size, const char *file)
{
	size_t i, table, bank;
	unsigned int fc, count = 0;
	char name[NAME_SIZE];
	FILE *f;

	for (i = 0; i + DIRECTORY_SIZE <= size; i += XT_SIZE) {
		table = get32(data + i);
		if (!table || table > size || size - table < 2 * BANK_STRIDE + BANK_SIZE ||
		    get32(data + i + XT_SIZE) != table + BANK_STRIDE ||
		    get32(data + i + 2 * XT_SIZE) != table + 2 * BANK_STRIDE)
			continue;
		if (word(data, size, get32(data + table), name) && !strcmp(name, "end0") &&
		    word(data, size, get32(data + table + UNUSED_SLOT * XT_SIZE), name) &&
		    !strcmp(name, "ferror") &&
		    word(data, size, get32(data + table + FC_START1 * XT_SIZE), name) &&
		    !strcmp(name, "start1"))
			break;
	}
	if (i + DIRECTORY_SIZE > size)
		return false;
	f = output(file);
	for (fc = 0; fc < FCODE_LIMIT; fc++) {
		bank = get32(data + i + XT_SIZE * (fc / BANK_ENTRIES));
		if (!bank || bank > size || size - bank < BANK_SIZE ||
		    !word(data, size, get32(data + bank + XT_SIZE * (fc % BANK_ENTRIES)), name) ||
		    !strcmp(name, "ferror")) {
			name[0] = 0;
		} else {
			if (f)
				fprintf(f, "0x%03x %s\n", fc, name);
			count++;
		}
		/* Use a private name only if all firmware banks agree. */
		if (fc >= FIRST_PRIVATE) {
			char *common = img->common[fc - FIRST_PRIVATE];
			if (!img->kernels)
				strcpy(common, name);
			else if (strcmp(common, name))
				common[0] = 0;
		}
	}
	finish(f);
	printf("FCode tables at kernel offset 0x%zx, %u named FCodes\n", table, count);
	return true;
}

#define U450_STRING_XT	  0x9d48 /* compiled (") */
#define U450_LITERAL_BIAS 1
#define U450_SUB_OFFSET	  (3 * SPARC_WORD_SIZE)
#define SPARC_SUB_G4_ONE  0x88212001	/* sub %g4, 1, %g4 */
#define INSTALL_CALL_SIZE (3 * XT_SIZE) /* literal xt, value, installer xt */

/* Early Ultra 450 kernels register the diagnostic library themselves.
 * Each call has a counted string, a literal biased by one and the same
 * installer. Check the SPARC sub instruction in the literal primitive. */
static void kernel_diagnostics(struct image *img, const u8 *d, size_t size)
{
	static const char first_name[] = ")error";
	size_t i;
	u32 setter = 0, fc;

	for (i = 0; i + XT_SIZE + 1 + sizeof(first_name) <= size; i += XT_SIZE)
		if (get32(d + i) == U450_STRING_XT && d[i + XT_SIZE] == sizeof(first_name) - 1 &&
		    !memcmp(d + i + XT_SIZE + 1, first_name, sizeof(first_name) - 1))
			break;
	for (fc = 0; fc < PRIVATE_COUNT && i + XT_SIZE < size && get32(d + i) == U450_STRING_XT;
	     fc++) {
		size_t n = d[i + XT_SIZE], start = i + XT_SIZE + 1;
		/* Skip the trailing NUL and align the call to a cell boundary. */
		size_t p = (start + n + XT_SIZE) & ~(XT_SIZE - 1);
		size_t lit;

		if (p + INSTALL_CALL_SIZE > size || !name_bytes(d + start, n))
			break;
		lit = get32(d + p);
		if (!fc)
			setter = get32(d + p + 2 * XT_SIZE);
		if (lit > size || size - lit < U450_SUB_OFFSET + SPARC_WORD_SIZE ||
		    get32(d + lit + U450_SUB_OFFSET) != SPARC_SUB_G4_ONE ||
		    get32(d + p + XT_SIZE) != FIRST_PRIVATE + fc + U450_LITERAL_BIAS ||
		    get32(d + p + 2 * XT_SIZE) != setter)
			break;
		memcpy(img->diag[fc], d + start, n);
		img->diag[fc][n] = 0;
		i = p + INSTALL_CALL_SIZE;
	}
}

/* Look up a local named-token or external-token preceding a b('). */
static void local_name(const u8 *data, size_t end, u16 token, char *name)
{
	size_t p;

	for (p = FCODE_HEADER_SIZE; p + FCODE_NAME_OFFSET + sizeof(u16) < end; p++) {
		size_t n = data[p + 1], start = p + FCODE_NAME_OFFSET;
		if ((data[p] != FC_NAMED_TOKEN && data[p] != FC_EXT_TOKEN) ||
		    start + n + sizeof(u16) > end || get16(data + start + n) != token ||
		    !name_bytes(data + start, n))
			continue;
		memcpy(name, data + start, n);
		name[n] = 0;
	}
}

/* .init emits a tick and a two-byte token, zero, a 32-bit literal
 * and set-token. In .lib each tick is followed by a two-byte call. */
#define TICK_SIZE	(1 + sizeof(u16))
#define LITERAL_SIZE	(1 + sizeof(u32))
#define INIT_ENTRY_SIZE (TICK_SIZE + 1 + LITERAL_SIZE + 1)
#define LIB_ENTRY_SIZE	(TICK_SIZE + sizeof(u16))
#define LIB_SETUP_SIZE	(LITERAL_SIZE + sizeof(u16) + 1)

/* Byte offsets from the new-token defining the .lib installer.
 * Its tail contains "0 slot @ set-token 1 slot +! b(;)".
 * The following definition initializes slot to FIRST_PRIVATE. */
#define LIB_SETTER_OFFSET	  1
#define LIB_FETCH_SLOT_OFFSET	  12
#define LIB_SET_TOKEN_OFFSET	  15
#define LIB_INCREMENT_SLOT_OFFSET 17
#define LIB_PLUS_STORE_OFFSET	  19
#define LIB_INITIALIZER_OFFSET	  29

static void diagnostics(struct image *img, const u8 *d, size_t size, const char *module)
{
	size_t p;
	u32 fc;

	if (!strcmp(module, ".init")) {
		/* ['] word 0 h# number set-token */
		for (p = FCODE_HEADER_SIZE; p + INIT_ENTRY_SIZE <= size; p++) {
			if (d[p] != FC_TICK || d[p + TICK_SIZE] != FC_ZERO ||
			    d[p + TICK_SIZE + 1] != FC_LIT ||
			    d[p + INIT_ENTRY_SIZE - 1] != FC_SET_TOKEN)
				continue;
			fc = get32(d + p + TICK_SIZE + 2);
			if (fc >= FIRST_PRIVATE && fc < FCODE_LIMIT)
				local_name(d, p, get16(d + p + 1), img->diag[fc - FIRST_PRIVATE]);
		}
	} else if (!strcmp(module, ".lib")) {
		/* The installer increments a variable after each set-token.
		 * Match its tail and the initialization of that same variable. */
		for (p = LIB_INITIALIZER_OFFSET; p + LIB_SETUP_SIZE + LIB_ENTRY_SIZE <= size; p++) {
			const u8 *installer = d + p - LIB_INITIALIZER_OFFSET;
			u16 setter, slot;

			if (d[p] != FC_LIT || get32(d + p + 1) != FIRST_PRIVATE ||
			    d[p + LIB_SETUP_SIZE - 1] != FC_STORE ||
			    d[p + LIB_SETUP_SIZE] != FC_TICK)
				continue;
			slot = get16(d + p + LITERAL_SIZE);
			setter = get16(d + p + LIB_SETUP_SIZE + TICK_SIZE);
			if (get16(installer + LIB_SETTER_OFFSET) != setter ||
			    get16(installer + LIB_FETCH_SLOT_OFFSET) != slot ||
			    get16(installer + LIB_INCREMENT_SLOT_OFFSET) != slot ||
			    installer[LIB_PLUS_STORE_OFFSET] != FC_PLUS_STORE ||
			    installer[LIB_PLUS_STORE_OFFSET + 1] != FC_SEMICOLON ||
			    installer[LIB_SET_TOKEN_OFFSET] != FC_SET_TOKEN ||
			    installer[LIB_SET_TOKEN_OFFSET + 1] != FC_ONE)
				continue;
			p += LIB_SETUP_SIZE;
			for (fc = 0; fc < PRIVATE_COUNT && p + LIB_ENTRY_SIZE <= size &&
				     d[p] == FC_TICK && get16(d + p + TICK_SIZE) == setter;
			     fc++, p += LIB_ENTRY_SIZE)
				local_name(d, p, get16(d + p + 1), img->diag[fc]);
			return;
		}
	}
}

static void save_names(struct image *img)
{
	FILE *f = output("private.fcodes");
	unsigned int i;

	if (!f)
		return;
	for (i = 0; i < PRIVATE_COUNT; i++) {
		const char *name = img->diag[i][0] ? img->diag[i] : img->common[i];
		if (name[0])
			fprintf(f, "0x%03x %s\n", FIRST_PRIVATE + i, name);
	}
	finish(f);
}

static void payload(struct image *img, const char *name, size_t offset, const u8 *data, size_t size,
		    bool compressed)
{
	char file[64];
	size_t n = fcode_length(data, size);

	if (n) {
		snprintf(file, sizeof(file), "%08zx-%s%s.fc", offset, name,
			 compressed ? "-0000" : "");
		part(data, offset, n, file);
		diagnostics(img, data, n, name);
		img->programs++;
	} else if (size >= sizeof(u16) && get16(data) == SPARC_BA_ANNUL_HI &&
		   (!strcmp(name, "OBP") || !strcmp(name, "bootprom"))) {
		snprintf(file, sizeof(file), "%08zx-kernel.bin", offset);
		part(data, offset, size, file);
		snprintf(file, sizeof(file), "%08zx-kernel.words", offset);
		dictionary(data, size, file);
		snprintf(file, sizeof(file), "%08zx-kernel.fcodes", offset);
		if (!tables(img, data, size, file)) {
			fprintf(stderr, "sparcrom: no FCode tables in kernel at 0x%zx\n", offset);
			memset(img->common, 0, sizeof(img->common));
			img->partial = true;
		}
		kernel_diagnostics(img, data, size);
		img->kernels++;
	}
}

static void module(struct image *img, const char *name, const u8 *data, size_t pos, size_t end)
{
	size_t n, used;
	u8 *expanded;
	bool comp = end - pos >= sizeof(COMP_MAGIC) - 1 &&
		    !memcmp(data + pos, COMP_MAGIC, sizeof(COMP_MAGIC) - 1);
	u32 expected = 0;

	if (comp) {
		if (end - pos < COMP_HEADER_SIZE)
			goto bad;
		expected = get32(data + pos + COMP_LENGTH_OFFSET);
		pos += COMP_HEADER_SIZE;
	} else if (!strcmp(name, "OBP")) {
		/* OpenBoot 3 embeds the kernel stream after its loader. */
		while (pos + LZW_HEADER_SIZE <= end && !lzw_header(data + pos))
			pos += SPARC_WORD_SIZE;
		if (pos + LZW_HEADER_SIZE > end)
			return;
	} else {
		payload(img, name, pos, data + pos, end - pos, false);
		return;
	}
	expanded = sun_lzw(data + pos, end - pos, &used, &n);
	if (!expanded || (comp && n != expected)) {
		free(expanded);
		goto bad;
	}
	if (img->streams)
		fprintf(img->streams, "0x%zx\t0x%zx\t%s\t%zu\n", pos, pos + used, name, n);
	payload(img, name, pos, expanded, n, true);
	free(expanded);
	return;
bad:
	fprintf(stderr, "sparcrom: invalid compressed %s at 0x%zx\n", name, pos);
	img->partial = true;
}

int obmd(const u8 *data, size_t size)
{
	struct image img = { 0 };
	FILE *modules;
	size_t p, n, i;
	unsigned int count = 0;
	char name[OBMD_NAME_SIZE + 1];

	if (size < OBMD_HEADER_SIZE || get32(data + OBMD_LENGTH_OFFSET) > size - OBMD_HEADER_SIZE) {
		fprintf(stderr, "sparcrom: truncated OBMD image\n");
		return 1;
	}
	printf("OBMD modules (stored offsets, expanded lengths)\n");
	modules = output("modules.tsv");
	img.streams = output("compression.tsv");
	if (modules)
		fprintf(modules, "offset\tmodule\tstored_bytes\n");
	if (img.streams)
		fprintf(img.streams, "offset\tend_exclusive\tmodule\texpanded_bytes\n");

	/* Containers such as obdiag contain their own aligned records. */
	for (p = 0; p + OBMD_MAGIC_SIZE <= size; p += SPARC_WORD_SIZE) {
		if (memcmp(data + p, OBMD_MAGIC, OBMD_MAGIC_SIZE))
			continue;
		if (size - p < OBMD_HEADER_SIZE ||
		    get32(data + p + OBMD_LENGTH_OFFSET) > size - p - OBMD_HEADER_SIZE) {
			fprintf(stderr, "sparcrom: truncated OBMD module at 0x%zx\n", p);
			img.partial = true;
			continue;
		}
		n = get32(data + p + OBMD_LENGTH_OFFSET);
		for (i = 0; i < OBMD_NAME_SIZE && data[p + OBMD_NAME_OFFSET + i]; i++) {
			u8 c = data[p + OBMD_NAME_OFFSET + i];
			name[i] = isalnum(c) || strchr(",._-+", c) ? c : '_';
		}
		name[i] = 0;
		if (!i)
			strcpy(name, "unnamed");
		if (!strcmp(name, "OBP"))
			printf("OpenBoot %u.%u.%u at 0x%zx\n", data[p + OBP_VERSION_OFFSET],
			       data[p + OBP_VERSION_OFFSET + 1], data[p + OBP_VERSION_OFFSET + 2],
			       p);
		if (modules)
			fprintf(modules, "0x%zx\t%s\t%zu\n", p, name, n);
		module(&img, name, data, p + OBMD_HEADER_SIZE, p + OBMD_HEADER_SIZE + n);
		count++;
	}
	finish(modules);
	finish(img.streams);
	save_names(&img);
	printf("%u module%s, %u kernel%s, %u FCode program%s\n", count, count == 1 ? "" : "s",
	       img.kernels, img.kernels == 1 ? "" : "s", img.programs,
	       img.programs == 1 ? "" : "s");
	if (!img.kernels && !img.programs) {
		fprintf(stderr, "sparcrom: no OpenBoot kernel or FCode in OBMD image\n");
		return 1;
	}
	return img.partial ? 2 : 0;
}
