/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  detok.c parameter parsing and main detokenizer loop.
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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "longopts.h"
#include "version.h"
#include "detok.h"
#include "stream.h"
#include "addfcodes.h"
#include "report.h"
#include "forth.h"

#define CORE_COPYR                                  \
	"(C) Copyright 2001-2026 Stefan Reinauer\n" \
	"(C) Copyright 2006 coresystems GmbH"
#define IBM_COPYR "(C) Copyright 2005 IBM Corporation.  All Rights Reserved."

bool verbose = false;
bool decode_all = false;
bool show_linenumbers = false;
bool show_offsets = false;
bool use_tabs = false;
bool ignore_length = false;
bool fcode_v2 = false;
bool mac_fcode = false;

/*   Param is FALSE when beginning to detokenize,
 *       TRUE preceding an exit   */
static void print_copyright(bool is_error)
{
	typedef void (*vfunct)(char *); /*  Pointer to function returning void  */
	vfunct pfunct;
	char buffr[512];

	sprintf(buffr, "Welcome to detok - FCode detokenizer v" FCODE_UTILS_VERSION "\n" CORE_COPYR
		       "\n" IBM_COPYR "\n"
		       "Written by Stefan Reinauer\n"
		       "This program is free software; you may redistribute it "
		       "under the terms of\nthe GNU General Public License v2. "
		       "This program has absolutely no warranty.\n\n");

	pfunct = (is_error ? (vfunct) printf : printremark);

	(*pfunct)(buffr);
}

static void usage(char *name)
{
	printf("usage: %s [OPTION]... [FCODE-FILE]...\n\n"
	       "         -v, --verbose     print token numbers (definitions with -s)\n"
	       "         -a, --all         don't stop at end0\n"
	       "         -n, --linenumbers print line numbers\n"
	       "         -o, --offsets     print byte offsets\n"
	       "         -r, --report      report the tokens defined and used\n"
	       "         -s, --source      print Forth source for toke\n"
	       "         -t, --tabs        indent with tabs\n"
	       "         -i, --ignore-length  decode past the FCode length\n"
	       "         -f, --fcodes      add FCodes from list-file\n"
	       "         -2, --fcode2      use FCode 2.x names\n"
	       "         -3, --fcode3      use FCode 3.x names (default)\n"
	       "         -m, --mac         read the FCode of Apple's Open Firmware\n"
	       "         -M, --mac-version VERSION  -m, for an older version of it\n"
	       "         -V, --version     print the version and copyright\n"
	       "         -h, --help        print this help text\n\n",
	       name);
}

int main(int argc, char **argv)
{
	int c;
	const char *optstring = "vVhanortisf:23mM:?";
	int linenumbers = 0;
	bool add_vfcodes = false;
	char *vfc_filnam = NULL;
	int status = 0; /*  1 if a file could not be read  */

	while (1) {
#ifdef HAVE_GETOPT_LONG
		int option_index = 0;
		static struct option long_options[] = {
			{ "verbose", 0, 0, 'v' },     { "version", 0, 0, 'V' },
			{ "help", 0, 0, 'h' },	      { "all", 0, 0, 'a' },
			{ "linenumbers", 0, 0, 'n' }, { "offsets", 0, 0, 'o' },
			{ "report", 0, 0, 'r' },      { "source", 0, 0, 's' },
			{ "tabs", 0, 0, 't' },	      { "ignore-length", 0, 0, 'i' },
			{ "fcodes", 1, 0, 'f' },      { "fcode2", 0, 0, '2' },
			{ "fcode3", 0, 0, '3' },      { "mac", 0, 0, 'm' },
			{ "mac-version", 1, 0, 'M' }, { 0, 0, 0, 0 }
		};

		c = getopt_long(argc, argv, optstring, long_options, &option_index);
#else
		c = getopt(argc, argv, optstring);
#endif
		if (c == -1)
			break;

		switch (c) {
		case 'v':
			verbose = true;
			break;
		case 'V':
			print_copyright(true);
			return 0;
		case 'a':
			decode_all = true;
			break;
		case 'n':
			linenumbers |= 1;
			show_linenumbers = true;
			break;
		case 'o':
			linenumbers |= 2;
			show_linenumbers = true;
			show_offsets = true;
			break;
		case 'r':
			show_report = true;
			break;
		case 's':
			forth_output = true;
			break;
		case 't':
			use_tabs = true;
			break;
		case 'i':
			ignore_length = true;
			break;
		case 'f':
			add_vfcodes = true;
			vfc_filnam = optarg;
			break;
		case '2':
		case '3':
			fcode_v2 = c == '2';
			break;
		case 'm':
			mac_fcode = true;
			break;
		case 'M':
			mac_fcode = true;
			if (!set_mac_version(optarg)) {
				printf("%s: unknown version %s.  The versions are:\n", argv[0],
				       optarg);
				list_mac_versions();
				return 1;
			}
			break;
		case 'h':
			print_copyright(true);
			usage(argv[0]);
			return 0;
		case '?':
			/*  getopt() returns a '?' for "-?", but also for an
			 *  option that is unknown or lacks its argument.
			 *  For "-?", optopt is 0 or '?', depending on the
			 *  C library; for a wrong short option, it is that
			 *  option. An unknown long option may leave it 0.
			 */
			print_copyright(true);
			usage(argv[0]);
			if ((optopt && optopt != '?') || strncmp(argv[optind - 1], "--", 2) == 0)
				return 1;
			return 0;
		default:
			print_copyright(true);
			printf("%s: unknown option.\n", argv[0]);
			usage(argv[0]);
			return 1;
		}
	}

	/*  toke writes the FCode of the versions that  -m  reads  */
	if (mac_version && forth_output) {
		printf("%s: -s cannot be used with -M.\n", argv[0]);
		return 1;
	}

	if (verbose)
		print_copyright(false);

	if (linenumbers > 2)
		printremark("Line numbers will be disabled in favour of offsets.\n");

	if (optind >= argc) {
		print_copyright(true);
		printf("%s: filename missing.\n", argv[0]);
		usage(argv[0]);
		return 1;
	}

	init_dictionary();

	if (add_vfcodes) {
		if (add_fcodes_from_list(vfc_filnam)) {
			freeze_dictionary();
		}
	}

	while (optind < argc) {

		if (init_stream(argv[optind])) {
			printf("Could not open file \"%s\".\n", argv[optind]);
			status = 1;
			optind++;
			continue;
		}
		if (forth_output)
			forth_detokenize();
		else
			detokenize();
		close_stream();

		optind++;
		reset_dictionary();
	}

	printf("\n");

	return status;
}
