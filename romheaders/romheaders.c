/*
 *                     OpenBIOS - free your system!
 *                         ( romheaders utility )
 *
 *  This program is part of a free implementation of the IEEE 1275-1994
 *  Standard for Boot (Initialization Configuration) Firmware.
 *
 *  Copyright (C) 2001-2026 Stefan Reinauer
 *  Copyright (C) 2006 coresystems GmbH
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
 *         Modifications made in 2005 by IBM Corporation
 *      (C) Copyright 2005 IBM Corporation.  All Rights Reserved.
 *      Modifications Author:  David L. Paktor    dlpaktor@us.ibm.com
 **************************************************************************** */

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

/*   We needn't be concerned with the endian-ness of the host,
 *       only with the endian-ness of the data.
 */

#include "longopts.h"
#include "version.h"
#include "types.h"
#include "pcihdr.h"

char *rom = NULL;
size_t romlen = 0;

/*  Prototypes for functions exported from  devsupp/pci/classcodes.c   */

char *pci_device_class_name(u32 code);
char *pci_code_type_name(unsigned char code);

/*  Functions local to this file:
	    bool dump_rom_header(rom_header_t *data);
	    bool dump_pci_data(pci_data_t *data);
	    void dump_platform_extensions(u8 type, rom_header_t *data,
					  size_t left);
 */

static bool dump_rom_header(rom_header_t *data)
{ /*  Return TRUE for "no problem"  */
	const u16 pci_header_signature = 0x55aa;
	u16 sig = BIG_ENDIAN_WORD_FETCH(data->signature);
	int i;

	printf("PCI Expansion ROM Header:\n");

	printf("  Signature: 0x%04x (%s)\n", sig, sig == pci_header_signature ? "Ok" : "Not Ok");

	printf("  CPU unique data:");
	for (i = 0; i < 16; i++) {
		printf(" 0x%02x", data->reserved[i]);
		if (i == 7)
			printf("\n                  ");
	}

	printf("\n  Pointer to PCI Data Structure: 0x%04x\n\n",
	       LITTLE_ENDIAN_WORD_FETCH(data->data_ptr));

	return ((sig == pci_header_signature));
}

static bool dump_pci_data(pci_data_t *data)
{ /*  Return TRUE for "no problem"  */
	const u32 pci_data_hdr = PCI_DATA_HDR;

	u32 sig = BIG_ENDIAN_LONG_FETCH(data->signature);
	u32 classcode = CLASS_CODE_FETCH(data->class_code);
	u32 dlen = (u32) LITTLE_ENDIAN_WORD_FETCH(data->dlen);
	u32 ilen = (u32) LITTLE_ENDIAN_WORD_FETCH(data->ilen);

	printf("PCI Data Structure:\n");
	printf("  Signature: 0x%04x '%c%c%c%c' ", sig, sig >> 24, (sig >> 16) & 0xff,
	       (sig >> 8) & 0xff, sig & 0xff);
	printf("(%s)\n", sig == pci_data_hdr ? "Ok" : "Not Ok");

	printf("  Vendor ID: 0x%04x\n", LITTLE_ENDIAN_WORD_FETCH(data->vendor));
	printf("  Device ID: 0x%04x\n", LITTLE_ENDIAN_WORD_FETCH(data->device));
	printf("  Vital Product Data:  0x%04x\n", LITTLE_ENDIAN_WORD_FETCH(data->vpd));
	printf("  PCI Data Structure Length: 0x%04x (%d bytes)\n", dlen, dlen);
	printf("  PCI Data Structure Revision: 0x%02x\n", data->drevision);
	printf("  Class Code: 0x%06x (%s)\n", classcode, pci_device_class_name(classcode));
	printf("  Image Length: 0x%04x blocks (%d bytes)\n", ilen, ilen * 512);
	printf("  Revision Level of Code/Data: 0x%04x\n",
	       (u32) LITTLE_ENDIAN_WORD_FETCH(data->irevision));
	printf("  Code Type: 0x%02x (%s)\n", data->code_type, pci_code_type_name(data->code_type));
	printf("  Last-Image Flag: 0x%02x (%slast image in ROM)\n", data->last_image_flag,
	       data->last_image_flag & 0x80 ? "" : "not ");
	printf("  Reserved: 0x%04x\n\n", LITTLE_ENDIAN_WORD_FETCH(data->reserved_2));

	return ((sig == PCI_DATA_HDR));
}

/*  The bytes of an x86 option rom, up to its initialization size, add
 *  up to zero.  left is the number of bytes from the image to the end
 *  of the file.
 */
static void dump_x86_checksum(rom_header_t *data, size_t left)
{
	const u8 *bytes = (const u8 *) data;
	size_t size = data->reserved[0] * 512, indx;
	u8 sum = 0;

	if (size == 0 || size > left) {
		printf("  Checksum: not checked, the initialization size "
		       "is %s\n",
		       size == 0 ? "0" : "past the end of the file");
		return;
	}
	for (indx = 0; indx < size; indx++)
		sum += bytes[indx];
	if (sum == 0)
		printf("  Checksum: Ok\n");
	else
		printf("  Checksum: the bytes add up to 0x%02x, not 0\n", sum);
}

static void dump_platform_extensions(u8 type, rom_header_t *data, size_t left)
{
	const u32 efi_header_signature = 0x0ef1;
	efirom_header_t *efidata;
	u32 entry, efi_sig;
	u16 subsystem, machine, init_size;

	switch (type) {
	case 0x00:
		printf("Platform specific data for x86 compliant option rom:\n");
		printf("  Initialization Size: 0x%02x (%d bytes)\n", data->reserved[0],
		       data->reserved[0] * 512);
		dump_x86_checksum(data, left);

		/* We do a hack here - implement a jump disasm to be able
		 * to output correct offset for init code. Once again x86
		 * is ugly.
		 */

		switch (data->reserved[1]) {
		case 0xeb: /* short jump */
			entry = data->reserved[2] + 2;
			/* a short jump instruction is 2 bytes,
			 * we have to add those to the offset
			 */
			break;
		case 0xe9: /* jump */
			entry = ((data->reserved[3] << 8) | data->reserved[2]) + 3;
			/* jump is 3 bytes, so add them */
			break;
		default:
			entry = 0;
			break;
		}

		if (entry) {
			/* 0x55aa rom signature plus 1 byte len */
			entry += 3;
			printf("  Entry point for INIT function:"
			       " 0x%x\n\n",
			       entry);
		} else
			printf("  Unable to determine entry point for INIT"
			       " function. Please report.\n\n");

		break;
	case 0x01:
		printf("Platform specific data for Open Firmware compliant ROM:\n");
		printf("  Pointer to FCode program: 0x%04x\n\n",
		       data->reserved[1] << 8 | data->reserved[0]);
		break;
	case 0x03:
		efidata = (efirom_header_t *) data;
		efi_sig = LITTLE_ENDIAN_LONG_FETCH(efidata->efi_signature);
		if (efi_sig != efi_header_signature) {
			printf("EFI signature 0x%08x is not 0x%08x.\n", efi_sig,
			       efi_header_signature);
			printf("  This is not a valid EFI option rom.\n\n");
			break;
		}
		subsystem = LITTLE_ENDIAN_WORD_FETCH(efidata->efi_subsystem);
		machine = LITTLE_ENDIAN_WORD_FETCH(efidata->efi_machine_type);
		init_size = LITTLE_ENDIAN_WORD_FETCH(efidata->initialization_size);

		printf("Platform specific data for EFI compliant option rom:\n");
		printf("  Initialization Size: 0x%04x (%d bytes)\n", init_size, init_size * 512);
		printf("  EFI Signature: 0x%08x\n", efi_sig);
		printf("  EFI Subsystem: %d (%s)\n", subsystem, efi_subsystem_name(subsystem));
		printf("  EFI Machine Type: 0x%04x (%s)\n", machine,
		       efi_machine_type_name(machine));
		printf("  EFI Image is %scompressed\n",
		       LITTLE_ENDIAN_WORD_FETCH(efidata->compression_type) ? "" : "not ");
		printf("  EFI Image Header Offset: 0x%04x\n\n",
		       LITTLE_ENDIAN_WORD_FETCH(efidata->efi_image_header_offset));
		break;
	case 0xff:
		/*  Not assigned by the PCI specs, but used by iPXE  */
		printf("This looks like an iPXE ROM (full length). If there is\n");
		printf("  also a code type 0x00 ROM, that one is an iPXE MROM (stub).\n\n");
		break;
	default:
		printf("Parsing of platform specific data not available for this image\n\n");
	}
}

/*  Compare the end of the last image with the end of the file.  end is
 *  the offset at which the last image ends according to its Image
 *  Length; last is false if no image has the last-image flag.
 */
static void dump_file_end(size_t end, bool last)
{
	if (end > romlen) {
		printf("The last image ends %zu (0x%zx) bytes past the end "
		       "of the file.\n",
		       end - romlen, end - romlen);
	} else if (end < romlen) {
		const u8 *p = (const u8 *) rom + end;
		size_t extra = romlen - end, indx;
		bool all_00 = true, all_ff = true;

		for (indx = 0; indx < extra; indx++) {
			if (p[indx] != 0x00)
				all_00 = false;
			if (p[indx] != 0xff)
				all_ff = false;
		}
		printf("File has %zu (0x%zx) extra bytes after the last "
		       "image%s.\n",
		       extra, extra,
		       all_ff	? ", all 0xff"
		       : all_00 ? ", all 0x00"
				: "");
	}
	if (!last)
		printf("No image has the last-image flag set.\n");
}

/* Copy exactly one FCode program, optionally with its PCI prefix.
 * Check the complete range before writing anything to standard output.
 */
static int extract_fcode(const u8 *image, size_t left, unsigned long wanted, bool prefix)
{
	size_t offset = 0;
	u32 length;
	const u8 *program;

	if (left >= 2 && BIG_ENDIAN_WORD_FETCH(image) == 0x55aa) {
		unsigned long number = 1;

		for (;;) {
			const rom_header_t *hdr = (const rom_header_t *) image;
			pci_data_t data;
			size_t ds, dlen, size;

			if (left < sizeof(*hdr) || BIG_ENDIAN_WORD_FETCH(hdr->signature) != 0x55aa)
				goto invalid;
			ds = LITTLE_ENDIAN_WORD_FETCH(hdr->data_ptr);
			if (ds < offsetof(rom_header_t, padd) || ds > left ||
			    left - ds < sizeof(data))
				goto invalid;
			memcpy(&data, image + ds, sizeof(data));
			size = LITTLE_ENDIAN_WORD_FETCH(data.ilen) * 512;
			dlen = LITTLE_ENDIAN_WORD_FETCH(data.dlen);
			if (BIG_ENDIAN_LONG_FETCH(data.signature) != PCI_DATA_HDR ||
			    dlen < sizeof(data) || ds + dlen > size || ds + dlen > left)
				goto invalid;

			if (data.code_type == 1 && (!wanted || wanted == number)) {
				/* A trimmed last image may omit its padding. */
				if (size < left)
					left = size;
				offset = LITTLE_ENDIAN_WORD_FETCH(hdr->reserved);
				if (!offset)
					offset = ds + dlen;
				if (offset < offsetof(rom_header_t, padd) ||
				    (offset >= ds && offset < ds + dlen))
					goto invalid;
				if (offset < ds)
					left = ds;
				break;
			}
			if (number == wanted || (data.last_image_flag & 0x80))
				goto missing;
			if (size > left)
				goto invalid;
			image += size;
			left -= size;
			number++;
		}
	} else if (wanted > 1) {
		goto missing;
	}

	if (offset > left || left - offset < 8)
		goto invalid;
	program = image + offset;
	if ((program[0] < 0xf0 || program[0] > 0xf3) && program[0] != 0xfd)
		goto invalid;
	length = BIG_ENDIAN_LONG_FETCH((program + 4));
	if (length < 9 || length > left - offset)
		goto invalid;

	if (prefix) {
		program = image;
		length += offset;
	}
	if (fwrite(program, 1, length, stdout) != length || fflush(stdout)) {
		perror("romheaders: writing FCode");
		return 1;
	}
	return 0;

missing:
	fprintf(stderr, "romheaders: no matching Open Firmware image\n");
	return 1;
invalid:
	fprintf(stderr, "romheaders: invalid or truncated ROM or FCode header\n");
	return 1;
}

static void usage(FILE *dest, const char *name)
{
	fprintf(dest, "Usage: %s [-x|-X [-i image]] file\n", name);
}

int main(int argc, char **argv)
{
	char *name;
	FILE *romfile;
	struct stat finfo;

	rom_header_t *rom_header;
	pci_data_t *pci_data;

	int i = 1;
	int status = 0;	   /*  1 if an image could not be decoded  */
	bool last = false; /*  An image has the last-image flag  */
	u32 ilen = 0;

	bool extract = false, prefix = false;
	unsigned long wanted = 0;
	int opt;

	while (1) {
		char *end;
#ifdef HAVE_GETOPT_LONG
		static const struct option long_options[] = { { "version", 0, 0, 'V' },
							      { "help", 0, 0, 'h' },
							      { 0, 0, 0, 0 } };

		opt = getopt_long(argc, argv, "xXi:Vh", long_options, NULL);
#else
		opt = getopt(argc, argv, "xXi:Vh");
#endif
		if (opt == -1)
			break;

		switch (opt) {
		case 'V':
			printf("romheaders (fcode-utils) " FCODE_UTILS_VERSION "\n");
			return 0;
		case 'h':
			usage(stdout, argv[0]);
			return 0;
		case 'x':
		case 'X':
			extract = true;
			prefix = opt == 'X';
			break;
		case 'i':
			errno = 0;
			wanted = strtoul(optarg, &end, 10);
			if (errno || *optarg < '0' || *optarg > '9' || *end || !wanted)
				goto usage;
			break;
		default:
			goto usage;
		}
	}
	if (argc - optind != 1 || (wanted && !extract))
		goto usage;
	name = argv[optind];

	/*  Take the size of the file that was opened, not of the name  */
	romfile = fopen(name, "rb");
	if (!romfile) {
		fprintf(stderr, "Error while opening file\n");
		return 1;
	}

	if (fstat(fileno(romfile), &finfo)) {
		fprintf(stderr, "Error while reading file information.\n");
		fclose(romfile);
		return 1;
	}

	romlen = finfo.st_size;

	rom = malloc(romlen);
	if (!rom) {
		fprintf(stderr, "Out of memory.\n");
		fclose(romfile);
		return 1;
	}

	if (fread(rom, romlen, 1, romfile) != 1) {
		fprintf(stderr, "Error while reading file\n");
		fclose(romfile);
		free(rom);
		return 1;
	}

	fclose(romfile);

	if (extract) {
		status = extract_fcode((const u8 *) rom, romlen, wanted, prefix);
		free(rom);
		return status;
	}

	rom_header = (rom_header_t *) rom;

	do {
		size_t left = romlen - ((char *) rom_header - rom);
		u16 data_ptr;

		printf("\nImage %d:\n", i);
		if (left < sizeof(rom_header_t)) {
			printf("ROM header is truncated. Bailing out.\n");
			status = 1;
			break;
		}
		if (!dump_rom_header(rom_header)) {
			printf("ROM header error occurred. Bailing out.\n");
			if (i == 1)
				printf("  Check for extra bytes before the "
				       "option rom.\n");
			status = 1;
			break;
		}

		data_ptr = LITTLE_ENDIAN_WORD_FETCH(rom_header->data_ptr);
		if (data_ptr > left || left - data_ptr < sizeof(pci_data_t)) {
			printf("PCI Data Structure is outside of the file. "
			       "Bailing out.\n");
			status = 1;
			break;
		}
		pci_data = (pci_data_t *) ((char *) rom_header + data_ptr);

		if (!dump_pci_data(pci_data)) {
			printf("PCI Data error occurred. Bailing out.\n");
			status = 1;
			break;
		}

		dump_platform_extensions(pci_data->code_type, rom_header, left);

		ilen = LITTLE_ENDIAN_WORD_FETCH(pci_data->ilen);
		if (pci_data->last_image_flag & 0x80) {
			last = true;
			break;
		}

		if (ilen == 0) {
			printf("Image Length is 0, but this is not the last "
			       "image. Bailing out.\n");
			status = 1;
			break;
		}
		rom_header = (rom_header_t *) ((char *) rom_header + ilen * 512);
		i++;
	} while ((char *) rom_header < rom + romlen);

	/*  Without the last-image flag, rom_header is already past the
	 *  last image.
	 */
	if (status == 0)
		dump_file_end((size_t) ((char *) rom_header - rom) +
				      (last ? (size_t) ilen * 512 : 0),
			      last);

	free(rom);
	return status;

usage:
	usage(stderr, argv[0]);
	return 1;
}
