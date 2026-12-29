// SPDX-License-Identifier: GPL-2.0-only
/*
 * List and split Sun OpenBoot ROMs. This file handles OpenBoot 2.x.
 *
 * The drivers are ordinary, word-aligned FCode programs. The kernel
 * following them is already compiled. Its 16-bit execution tokens are
 * offsets from the kernel entry point in units of 4 or 16 bytes.
 * Immediately before a named word are its name, a length byte with
 * flags in the top three bits, and the previous word's execution token.
 *
 * The FCode interpreter has a directory of execution tokens pointing
 * to three tables of 256 execution tokens each, 0x220 bytes apart.
 * Unassigned slots point to ferror. The execution tokens themselves
 * are NOT FCode numbers.
 */
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "sparcrom.h"
#include "checksum.h"
#include "longopts.h"
#include "version.h"

#define MAX_ROM_MIB	  16
#define PROM_MAGIC	  0x10010407
#define PROM_MAJOR_OFFSET 12
#define PROM_MINOR_OFFSET 14
#define PROM_VECTOR_SIZE  (PROM_MINOR_OFFSET + sizeof(u16))

/* The location of (lit) distinguishes the two execution token scales. */
#define LIT_OFFSET_XT4	  0xf4
#define LIT_OFFSET_XT16	  0x128
#define XT_COUNT	  (UINT16_MAX + 1U)
#define XT_SIZE		  sizeof(u16)
#define NAME_FLAGS_OFFSET (XT_SIZE + 1)
#define BANK_SIZE	  (BANK_ENTRIES * XT_SIZE)
#define BANK_STRIDE	  (BANK_SIZE + BANK_FLAGS_SIZE)
#define DIRECTORY_SIZE	  (BASE_BANKS * XT_SIZE)

#define MIRROR_PAGE_SIZE  (8 * 1024)
#define MIRROR_BLOCK_SIZE (4 * MIRROR_PAGE_SIZE)

#define FCODE_MAX_FORMAT      0x08
#define FCODE_CHECKSUM_OFFSET 2
#define FCODE_LENGTH_OFFSET   4

static u8 *rom;
static size_t size, kernel, unit;
static const char *outdir;

static u16 be16(size_t p)
{
	return get16(rom + p);
}

static u32 be32(size_t p)
{
	return get32(rom + p);
}

FILE *output(const char *name)
{
	char path[1024];
	FILE *f;
	static bool created;

	if (!outdir)
		return NULL;
	if (!created && mkdir(outdir, 0777) && errno != EEXIST) {
		perror(outdir);
		exit(1);
	}
	created = true;
	if (snprintf(path, sizeof(path), "%s/%s", outdir, name) >= (int) sizeof(path)) {
		fprintf(stderr, "sparcrom: output path too long\n");
		exit(1);
	}
	f = fopen(path, "wb");
	if (!f) {
		perror(path);
		exit(1);
	}
	return f;
}

void finish(FILE *f)
{
	if (f && (ferror(f) || fclose(f))) {
		fprintf(stderr, "sparcrom: write failed in %s\n", outdir);
		exit(1);
	}
}

void part(const u8 *data, size_t start, size_t length, const char *name)
{
	FILE *f = output(name);

	printf("  0x%08zx  0x%08zx  %s\n", start, length, name);
	if (f) {
		fwrite(data, 1, length, f);
		finish(f);
	}
}

/* The kernel stores the build date as a counted string. */
static void build_date(void)
{
	static const char format[] = "dd/dd/dd dd:dd:dd";
	size_t p, i;

	for (p = kernel; p + sizeof(format) <= size; p++) {
		if (rom[p] != sizeof(format) - 1)
			continue;
		for (i = 0; format[i]; i++) {
			u8 c = rom[p + 1 + i];
			if (format[i] == 'd' ? !isdigit(c) : c != format[i])
				break;
		}
		if (!format[i]) {
			printf("Built %.*s\n", (int) i, rom + p + 1);
			return;
		}
	}
}

/* The PROM vector contains the release as two big-endian halfwords. */
static bool identify(void)
{
	static const u8 lit_header[] = { '(', 'l', 'i', 't', ')', NAME_PRESENT | 5, 0, 0 };
	size_t p, vector = size;

	for (p = 0; p + PROM_VECTOR_SIZE <= size; p += SPARC_WORD_SIZE)
		if (be32(p) == PROM_MAGIC && be16(p + PROM_MAJOR_OFFSET) == 2) {
			vector = p;
			break;
		}
	if (vector == size)
		return false;

	/* Look for the entry branch and the first dictionary header. */
	for (kernel = 0; kernel + LIT_OFFSET_XT16 + sizeof(lit_header) <= size;
	     kernel += SPARC_WORD_SIZE) {
		if (be16(kernel) != SPARC_BA_ANNUL_HI)
			continue;
		if (!memcmp(rom + kernel + LIT_OFFSET_XT4, lit_header, sizeof(lit_header)))
			unit = 4;
		else if (!memcmp(rom + kernel + LIT_OFFSET_XT16, lit_header, sizeof(lit_header)))
			unit = 16;
		else
			continue;
		printf("OpenBoot 2.%u, PROM vector at 0x%zx\n", be16(vector + PROM_MINOR_OFFSET),
		       vector);
		printf("Forth kernel at 0x%zx, %zu-byte execution token units\n", kernel, unit);
		return true;
	}
	return false;
}

/* A faulty dump can repeat the last 8 KiB three times in every 32 KiB.
 * Even a well-formed table then points at unrelated dictionary words.
 */
static bool mirrored(void)
{
	size_t p;

	if (size < 2 * MIRROR_BLOCK_SIZE || size % MIRROR_BLOCK_SIZE)
		return false;
	for (p = 0; p < size; p += MIRROR_BLOCK_SIZE)
		if (memcmp(rom + p + MIRROR_PAGE_SIZE, rom + p + 2 * MIRROR_PAGE_SIZE,
			   2 * MIRROR_PAGE_SIZE))
			return false;
	return true;
}

static bool word(u16 xt, char name[NAME_SIZE])
{
	size_t p = kernel + unit * xt;
	size_t len;

	if (!xt || p + XT_SIZE > size || !(rom[p - NAME_FLAGS_OFFSET] & NAME_PRESENT))
		return false;
	len = rom[p - NAME_FLAGS_OFFSET] & NAME_LENGTH_MASK;
	if (len + NAME_FLAGS_OFFSET > p - kernel ||
	    !name_bytes(rom + p - NAME_FLAGS_OFFSET - len, len))
		return false;
	memcpy(name, rom + p - NAME_FLAGS_OFFSET - len, len);
	name[len] = '\0';
	return true;
}

/* Keep headers linked into a vocabulary, excluding isolated matches. */
static void dictionary(void)
{
	enum { UNKNOWN, HEADER, LINKED, MULTIPLE };
	static u8 state[XT_COUNT];
	size_t p;
	unsigned int xt, last = UINT16_MAX, count = 0;
	char name[NAME_SIZE];
	FILE *f = output("kernel.words");

	for (xt = 1, p = kernel + unit; xt < XT_COUNT && p + XT_SIZE <= size; xt++, p += unit) {
		u16 prev = be16(p - XT_SIZE);

		if ((prev && !state[prev]) || !word(xt, name))
			continue;
		state[xt] = HEADER;
		if (prev && state[prev] < MULTIPLE)
			state[prev]++;
		/* The last definition can shadow an earlier one. */
		if (!strcmp(name, "stand-init-io"))
			last = xt;
	}
	if (f)
		fprintf(f, "# ROM offset  xt      name\n");
	for (xt = 1; xt <= last; xt++) {
		if (state[xt] == UNKNOWN)
			continue;
		/* A stray pair of bytes in a body can point to a real
		 * word. Only accept an unreferenced header as the head
		 * of a list when its predecessor links to it uniquely.
		 */
		if (state[xt] == HEADER && state[be16(kernel + xt * unit - XT_SIZE)] != LINKED)
			continue;
		count++;
		if (f && word(xt, name))
			fprintf(f, "0x%08zx    0x%04x  %s\n", kernel + xt * unit, xt, name);
	}
	finish(f);
	printf("%u linked dictionary names\n", count);
}

static bool tables(void)
{
	size_t p, table;
	unsigned int fc, count = 0;
	char name[NAME_SIZE];
	FILE *f;
	u16 unused;

	for (p = kernel; p + DIRECTORY_SIZE <= size; p += unit) {
		table = kernel + unit * be16(p);
		if (table + 2 * BANK_STRIDE + BANK_SIZE > size ||
		    kernel + unit * be16(p + XT_SIZE) != table + BANK_STRIDE ||
		    kernel + unit * be16(p + 2 * XT_SIZE) != table + 2 * BANK_STRIDE)
			continue;
		unused = be16(table + UNUSED_SLOT * XT_SIZE);
		if (word(unused, name) && !strcmp(name, "ferror") && word(be16(table), name) &&
		    !strcmp(name, "end0") && word(be16(table + FC_START1 * XT_SIZE), name) &&
		    !strcmp(name, "start1"))
			break;
	}
	if (p + DIRECTORY_SIZE > size)
		return false;

	f = output("kernel.fcodes");
	for (fc = 0; fc < BASE_BANKS * BANK_ENTRIES; fc++) {
		u16 xt = be16(table + (fc / BANK_ENTRIES) * BANK_STRIDE +
			      (fc % BANK_ENTRIES) * XT_SIZE);

		if (xt == unused || !word(xt, name))
			continue;
		if (f)
			fprintf(f, "0x%03x %s\n", fc, name);
		count++;
	}
	finish(f);
	printf("FCode tables at 0x%zx, %u named FCodes\n", table, count);
	return true;
}

size_t fcode_length(const u8 *data, size_t available)
{
	size_t n, i;
	u32 sum = 0;
	u16 checksum;

	if (available <= FCODE_HEADER_SIZE ||
	    (data[0] != FC_VERSION1 && (data[0] < FC_START0 || data[0] > FC_START4)) ||
	    data[1] > FCODE_MAX_FORMAT)
		return 0;
	checksum = get16(data + FCODE_CHECKSUM_OFFSET);
	n = get32(data + FCODE_LENGTH_OFFSET);
	if (n <= FCODE_HEADER_SIZE || n > available ||
	    (data[n - 1] != FC_END0 && data[n - 1] != FC_END1))
		return 0;
	for (i = FCODE_HEADER_SIZE; i < n; i++)
		sum += data[i];
	if (checksum != (u16) sum && checksum != sun_checksum(sum))
		return 0;
	return n;
}

/* A two-byte FCode in wire order for a byte pattern. */
#define TOKEN_BYTES(fc) ((fc) >> 8), ((fc) & 0xff)

/* Look for " foo" device-name or " foo" xdrstring " name" attribute.
 * Some probes only define a named word and call it.
 */
static void label(size_t p, size_t end, char name[NAME_SIZE])
{
	static const char probe[] = "probe-";
	static const u8 attr[] = { TOKEN_BYTES(FC_ENCODE_STRING), FC_STRING, 4, 'n', 'a', 'm', 'e',
				   TOKEN_BYTES(FC_PROPERTY) };
	size_t i;

	strcpy(name, "unnamed");
	for (; p + FCODE_NAME_OFFSET + sizeof(u16) < end; p++) {
		size_t n = rom[p + 1], start = p + FCODE_NAME_OFFSET, next = start + n;
		bool device;

		if ((rom[p] != FC_STRING && rom[p] != FC_NAMED_TOKEN) || next + sizeof(u16) > end ||
		    !name_bytes(rom + start, n))
			continue;
		device = rom[p] == FC_STRING &&
			 (be16(next) == FC_DEVICE_NAME ||
			  (next + sizeof(attr) <= end && !memcmp(rom + next, attr, sizeof(attr))));
		if (!device && (rom[p] != FC_NAMED_TOKEN || n < sizeof(probe) ||
				memcmp(rom + start, probe, sizeof(probe) - 1)))
			continue;
		memcpy(name, rom + start, n);
		name[n] = '\0';
		if (device)
			break;
	}
	for (i = 0; name[i]; i++)
		if (!isalnum((unsigned char) name[i]) && !strchr(",._-+", name[i]))
			name[i] = '_';
}

static unsigned int split(void)
{
	size_t p, start = 0, len;
	unsigned int count = 0;
	char name[NAME_SIZE], file[64];

	printf("  Offset      Length      File\n");
	for (p = 0; p < kernel; p += SPARC_WORD_SIZE) {
		len = fcode_length(rom + p, kernel - p);
		if (!len)
			continue;
		if (start < p) {
			snprintf(file, sizeof(file), "%08zx.bin", start);
			part(rom + start, start, p - start, file);
		}
		label(p + FCODE_HEADER_SIZE, p + len, name);
		snprintf(file, sizeof(file), "%08zx-%s.fc", p, name);
		part(rom + p, p, len, file);
		count++;
		start = p + len;
		p = (start - 1) & ~(size_t) (SPARC_WORD_SIZE - 1);
	}
	if (start < kernel) {
		snprintf(file, sizeof(file), "%08zx.bin", start);
		part(rom + start, start, kernel - start, file);
	}
	part(rom + kernel, kernel, size - kernel, "kernel.bin");
	printf("%u FCode program%s\n", count, count == 1 ? "" : "s");
	return count;
}

/* On a compressed SS1 or IPC, the vector and kernel are both inside
 * the stream. Accept a candidate only after checking the expanded ROM. */
static bool expand_rom(void)
{
	u8 *original = rom;
	size_t p, length = size, used;

	for (p = 0; p + LZW_HEADER_SIZE <= length; p += SPARC_WORD_SIZE) {
		if (!lzw_header(original + p))
			continue;
		rom = sun_lzw(original + p, length - p, &used, &size);
		if (rom && identify()) {
			printf("Sun LZW at 0x%zx, %zu bytes expanded to %zu bytes\n", p, used,
			       size);
			free(original);
			return true;
		}
		free(rom);
		rom = original;
		size = length;
	}
	return false;
}

static void usage(void)
{
	printf("usage: sparcrom [-d directory] rom-file\n"
	       "  -d directory   unpack OpenBoot into directory\n"
	       "  -V, --version  print the version\n"
	       "  -h, --help     print this help text\n");
}

int main(int argc, char **argv)
{
	FILE *f;
	struct stat st;
	int c;
	bool partial;

#ifdef HAVE_GETOPT_LONG
	static const struct option options[] = { { "version", 0, NULL, 'V' },
						 { "help", 0, NULL, 'h' },
						 { NULL, 0, NULL, 0 } };
	while ((c = getopt_long(argc, argv, "d:Vh", options, NULL)) != -1) {
#else
	while ((c = getopt(argc, argv, "d:Vh")) != -1) {
#endif
		switch (c) {
		case 'd':
			outdir = optarg;
			break;
		case 'V':
			printf("sparcrom (fcode-utils) " FCODE_UTILS_VERSION "\n");
			return 0;
		case 'h':
			usage();
			return 0;
		default:
			usage();
			return 1;
		}
	}
	if (optind != argc - 1) {
		usage();
		return 1;
	}

	f = fopen(argv[optind], "rb");
	if (!f || fstat(fileno(f), &st) || st.st_size <= 0 ||
	    st.st_size > MAX_ROM_MIB * 1024 * 1024) {
		fprintf(stderr, "sparcrom: expected a ROM image of up to %d MiB: %s\n", MAX_ROM_MIB,
			argv[optind]);
		if (f)
			fclose(f);
		return 1;
	}
	size = st.st_size;
	rom = malloc(size);
	if (!rom || fread(rom, 1, size, f) != size) {
		fprintf(stderr, "sparcrom: cannot read %s\n", argv[optind]);
		free(rom);
		fclose(f);
		return 1;
	}
	fclose(f);
	if (size >= OBMD_MAGIC_SIZE && !memcmp(rom, OBMD_MAGIC, OBMD_MAGIC_SIZE)) {
		int status = obmd(rom, size);
		free(rom);
		return status;
	}
	if (!identify() && !expand_rom()) {
		fprintf(stderr, "sparcrom: no recognized OpenBoot image in %s\n", argv[optind]);
		free(rom);
		return 1;
	}

	partial = mirrored();
	if (partial) {
		fprintf(stderr,
			"sparcrom: repeated 8 KiB pages throughout ROM; dictionary unreliable\n");
	} else {
		build_date();
		dictionary();
		if (!tables()) {
			fprintf(stderr, "sparcrom: cannot locate FCode tables\n");
			partial = true;
		}
	}
	if (!split())
		partial = true;
	free(rom);
	return partial ? 2 : 0;
}
