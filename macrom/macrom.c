/*
 *                     OpenBIOS - free your system!
 *                         ( macrom utility )
 *
 *  macrom.c - list and unpack the Open Firmware in the boot ROM of a
 *             PowerPC Macintosh
 *
 *  This program is part of a free implementation of the IEEE 1275-1994
 *  Standard for Boot (Initialization Configuration) Firmware.
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; version 2 of the License.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA, 02110-1301 USA
 *
 */

/* **************************************************************************
 *
 *      The layout, as found in the boot ROM of a 2005 Mac mini G4:
 *
 *      A loader block starts with a branch over its header.  At +8 the
 *          header holds the build date (BCD, 0xYYYYMMDD) and the size
 *          of the ROM;  from +16, pairs of 32-bit words describe its
 *          entries:  an offset from +8, whose bit 0 is set if the
 *          entry is compressed, and a length.  The ROM may hold the
 *          block twice, the second copy for updates.
 *
 *      Entry 1 is the loader block itself.  A compressed entry is LZSS
 *          data (a 4 KB window filled with spaces, written from 0xfee;
 *          a flag byte, low bit first, 1 for a literal;  a reference
 *          is two bytes, the position in their 12 low bits and the
 *          length less 3 in the 4 high bits of the second), starting
 *          on a 32-byte boundary.  One holds the Forth kernel, whose
 *          dictionary headers give each word's FCode number, followed
 *          by the FCode program that builds Open Firmware.
 *
 *      Another entry is a series of items, each with a 32-byte header:
 *          its length, including the header, and a name.  The LZSS
 *          data after it holds 16 bytes (a size, a PCI vendor and
 *          device ID and a class code, all ones where not used) and
 *          the FCode program for a built-in device.
 *
 **************************************************************************** */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include <sys/stat.h>
#include <unistd.h>

#include "longopts.h"
#include "version.h"

#define ITEM_HEADER 32
#define ITEM_PREFIX 16

static unsigned char *rom;
static size_t romlen;
static const char *outdir;

static unsigned long be32(const unsigned char *p)
{
	return ((unsigned long) p[0] << 24) | ((unsigned long) p[1] << 16) |
	       ((unsigned long) p[2] << 8) | p[3];
}

static void *xmalloc(size_t size)
{
	void *p = malloc(size ? size : 1);

	if (!p) {
		fprintf(stderr, "macrom: out of memory\n");
		exit(1);
	}
	return p;
}

/*  Unpack LZSS data;  return the result and its length in *outlen  */
static unsigned char *lzss(const unsigned char *in, size_t inlen, size_t *outlen)
{
	unsigned char ring[4096];
	unsigned int r = 0xfee, flags = 0;
	size_t i = 0, o = 0, size = inlen * 4 + 64;
	unsigned char *out = xmalloc(size);

	memset(ring, ' ', sizeof(ring));
	while (i < inlen) {
		unsigned int pos, len, k;

		flags >>= 1;
		if (!(flags & 0x100)) {
			flags = in[i++] | 0xff00;
			if (i >= inlen)
				break;
		}
		if (o + 18 > size) {
			size *= 2;
			out = realloc(out, size);
			if (!out) {
				fprintf(stderr, "macrom: out of memory\n");
				exit(1);
			}
		}
		if (flags & 1) {
			out[o++] = ring[r] = in[i++];
			r = (r + 1) & 0xfff;
			continue;
		}
		if (i + 1 >= inlen)
			break;
		pos = in[i] | ((in[i + 1] & 0xf0) << 4);
		len = (in[i + 1] & 0x0f) + 3;
		i += 2;
		for (k = 0; k < len; k++) {
			out[o++] = ring[r] = ring[(pos + k) & 0xfff];
			r = (r + 1) & 0xfff;
		}
	}
	*outlen = o;
	return out;
}

/*  The length of a valid FCode program at p, or 0  */
static size_t fcode_at(const unsigned char *p, size_t avail)
{
	unsigned long len, sum = 0;
	size_t i;

	if (avail < 8)
		return 0;
	if (p[0] != 0xfd && (p[0] < 0xf0 || p[0] > 0xf3))
		return 0;
	len = be32(p + 4);
	if (len <= 8 || len > avail)
		return 0;
	for (i = 8; i < len; i++)
		sum += p[i];
	if ((sum & 0xffff) != ((unsigned long) p[2] << 8 | p[3]))
		return 0;
	return len;
}

/*  Write a file in the output directory  */
static void write_file(const char *name, const unsigned char *data, size_t len)
{
	char path[1024];
	FILE *f;

	snprintf(path, sizeof(path), "%s/%s", outdir, name);
	f = fopen(path, "wb");
	if (!f || fwrite(data, 1, len, f) != len || fclose(f) != 0) {
		fprintf(stderr, "macrom: cannot write %s: %s\n", path, strerror(errno));
		exit(1);
	}
}

/*  The dictionary headers of the Forth kernel:  a link to the previous
 *      header (negative, a multiple of 4), two bytes, the FCode number,
 *      the length of the name, the name, and zeros up to the next
 *      multiple of 4.  Write the named FCodes as a list for  detok -f ,
 *      one name for each number.  Return the number of names.
 */
static int kernel_names(const unsigned char *k, size_t klen, FILE *list)
{
	static unsigned char seen[0x10000 / 8];
	size_t p;
	int count = 0;

	memset(seen, 0, sizeof(seen));
	for (p = 0; p + 12 <= klen; p += 4) {
		unsigned int n = k[p + 8], tok, i;
		unsigned long link, back;

		if (n < 1 || n > 31 || p + 9 + n + 3 > klen)
			continue;
		for (i = 0; i < n; i++)
			if (k[p + 9 + i] < 0x21 || k[p + 9 + i] > 0x7e)
				break;
		if (i < n)
			continue;
		for (i = 9 + n; i % 4; i++)
			if (k[p + i])
				break;
		if (i % 4)
			continue;
		/*  The link is negative:  how far back is the previous one  */
		link = be32(k + p);
		if (!(link & 0x80000000UL))
			continue;
		back = 0xffffffffUL - link + 1;
		if (back > 0x100000UL || back % 4)
			continue;
		tok = (k[p + 6] << 8) | k[p + 7];
		if (tok < 0x10 || (seen[tok / 8] & (1 << (tok % 8))))
			continue;
		seen[tok / 8] |= 1 << (tok % 8);
		count++;
		if (list)
			fprintf(list, "0x%03x %.*s\n", tok, (int) n, k + p + 9);
	}
	return count;
}

/*  An entry that unpacks to the Forth kernel and the FCode program  */
static void unpack_entry(int indx, size_t start, size_t inlen, int extract)
{
	size_t len, p, q, fclen = 0;
	unsigned char *data = lzss(rom + start, inlen, &len);
	char name[32];

	printf("  Entry %d: compressed, at 0x%zx, %zu bytes unpacked\n", indx, start, len);
	/*  The FCode program is the largest valid one;  the kernel is
	 *      before it.
	 */
	p = len;
	for (q = 0; q < len; q++) {
		size_t n = fcode_at(data + q, len - q);

		if (n > fclen) {
			fclen = n;
			p = q;
		}
	}
	if (p < len) {
		int names = kernel_names(data, p, NULL);

		printf("    Forth kernel: 0x%zx bytes, %d named FCodes\n", p, names);
		printf("    FCode program: at 0x%zx, 0x%zx bytes\n", p, fclen);
	}
	if (!extract) {
		free(data);
		return;
	}
	snprintf(name, sizeof(name), "entry%d.bin", indx);
	write_file(name, data, len);
	if (p < len) {
		char path[1024];
		FILE *list;

		write_file("kernel.bin", data, p);
		write_file("openfirmware.fc", data + p, fclen);
		snprintf(path, sizeof(path), "%s/kernel.fcodes", outdir);
		list = fopen(path, "w");
		if (!list) {
			fprintf(stderr, "macrom: cannot write %s: %s\n", path, strerror(errno));
			exit(1);
		}
		fprintf(list, "#  FCodes named by the Forth kernel, "
			      "for  detok -m -f\n");
		kernel_names(data, p, list);
		fclose(list);
	}
	free(data);
}

/*  The length of an item header at p, or 0  */
static size_t item_at(size_t p)
{
	unsigned long len;
	size_t i;

	if (p + ITEM_HEADER > romlen)
		return 0;
	len = be32(rom + p);
	if (len <= ITEM_HEADER || len > romlen - p)
		return 0;
	for (i = 4; i < ITEM_HEADER && rom[p + i]; i++)
		if (!isprint(rom[p + i]))
			return 0;
	if (i == 4 || i == ITEM_HEADER)
		return 0;
	return len;
}

/*  An entry that is a series of items  */
static void unpack_items(int indx, size_t start, int extract)
{
	size_t p, len;
	int n = 0;

	printf("  Entry %d: items, at 0x%zx\n", indx, start);
	for (p = start; (len = item_at(p)) != 0; p += len, n++) {
		size_t outlen, fclen = 0;
		unsigned char *data = lzss(rom + p + ITEM_HEADER, len - ITEM_HEADER, &outlen);
		const char *name = (const char *) rom + p + 4;
		char file[64], *c;

		printf("    %-26s at 0x%zx, %zu bytes unpacked", name, p, outlen);
		if (outlen >= ITEM_PREFIX) {
			unsigned long id = be32(data + 4);
			unsigned long class = be32(data + 8);

			if (id != 0xffffffffUL)
				printf(", PCI %04lx:%04lx", id & 0xffff, id >> 16);
			if (class != 0xffffffffUL)
				printf(", class %06lx", class);
			fclen = fcode_at(data + ITEM_PREFIX, outlen - ITEM_PREFIX);
		}
		if (fclen)
			printf(", FCode 0x%zx bytes", fclen);
		printf("\n");

		if (extract) {
			snprintf(file, sizeof(file), "%02d-%s.%s", n, name, fclen ? "fc" : "bin");
			for (c = file; *c; c++)
				if (!isalnum((unsigned char) *c) && !strchr(".,-_+", *c))
					*c = '_';
			if (fclen)
				write_file(file, data + ITEM_PREFIX, fclen);
			else if (outlen > ITEM_PREFIX)
				write_file(file, data + ITEM_PREFIX, outlen - ITEM_PREFIX);
			else
				write_file(file, data, outlen);
		}
		free(data);
	}
}

/*  A loader block at o:  its date, the size of the ROM, and a first
 *      entry within the ROM
 */
static int block_at(size_t o)
{
	unsigned long date, size, off, len;

	if (o + 0x20 > romlen)
		return 0;
	off = be32(rom + o + 16);
	len = be32(rom + o + 20);
	if (len == 0 || len > romlen || off >= romlen - (o + 8))
		return 0;
	date = be32(rom + o + 8);
	size = be32(rom + o + 12);
	if ((date >> 16) < 0x1990 || (date >> 16) > 0x2099)
		return 0;
	if (((date >> 8) & 0xff) < 1 || ((date >> 8) & 0xff) > 0x12)
		return 0;
	if ((date & 0xff) < 1 || (date & 0xff) > 0x31)
		return 0;
	return size == romlen;
}

static void list_block(size_t o, int extract)
{
	size_t base = o + 8;
	unsigned long date = be32(rom + base);
	int indx;

	printf("Loader block at 0x%zx, dated %04lx-%02lx-%02lx\n", o, date >> 16,
	       (date >> 8) & 0xff, date & 0xff);
	for (indx = 1; base + 8 * indx + 8 <= romlen; indx++) {
		unsigned long off = be32(rom + base + 8 * indx);
		unsigned long len = be32(rom + base + 8 * indx + 4);
		size_t start = base + (off & ~1UL);

		if (len == 0 || len > romlen || (off & ~1UL) >= romlen || start >= romlen)
			break;
		if (!(off & 1)) {
			if (len > romlen - start)
				break;
			printf("  Entry %d: data, at 0x%zx, 0x%lx bytes\n", indx, start, len);
			if (extract) {
				char name[32];

				snprintf(name, sizeof(name), "entry%d.bin", indx);
				write_file(name, rom + start, len);
			}
			continue;
		}
		start &= ~(size_t) 31;
		if (start == o)
			printf("  Entry %d: the loader block, 0x%lx bytes\n", indx, len);
		else if (item_at(start))
			unpack_items(indx, start, extract);
		else
			unpack_entry(indx, start, len < romlen - start ? len : romlen - start,
				     extract);
	}
}

static void usage(void)
{
	printf("usage: macrom [-d directory] rom-file\n\n"
	       "         -d directory  unpack the first loader block's "
	       "entries into directory\n"
	       "         -V, --version print the version\n"
	       "         -h, --help    print this help text\n\n");
}

int main(int argc, char **argv)
{
	FILE *f;
	struct stat st;
	size_t o;
	int c, blocks = 0;

	while (1) {
#ifdef HAVE_GETOPT_LONG
		static const struct option long_options[] = { { "version", 0, 0, 'V' },
							      { "help", 0, 0, 'h' },
							      { 0, 0, 0, 0 } };

		c = getopt_long(argc, argv, "d:Vh", long_options, NULL);
#else
		c = getopt(argc, argv, "d:Vh");
#endif
		if (c == -1)
			break;

		switch (c) {
		case 'V':
			printf("macrom (fcode-utils) " FCODE_UTILS_VERSION "\n");
			return 0;
		case 'd':
			outdir = optarg;
			break;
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
	if (!f || fstat(fileno(f), &st) || st.st_size <= 0) {
		fprintf(stderr, "macrom: cannot read %s\n", argv[optind]);
		if (f)
			fclose(f);
		return 1;
	}
	romlen = st.st_size;
	rom = xmalloc(romlen);
	if (fread(rom, romlen, 1, f) != 1) {
		fprintf(stderr, "macrom: cannot read %s\n", argv[optind]);
		fclose(f);
		return 1;
	}
	fclose(f);

	if (outdir && mkdir(outdir, 0777) && errno != EEXIST) {
		fprintf(stderr, "macrom: cannot create %s: %s\n", outdir, strerror(errno));
		return 1;
	}

	for (o = 0; o < romlen; o += 0x1000) {
		if (!block_at(o))
			continue;
		list_block(o, outdir && !blocks);
		blocks++;
	}
	if (!blocks) {
		fprintf(stderr, "macrom: no loader block found in %s\n", argv[optind]);
		return 1;
	}
	free(rom);
	return 0;
}
