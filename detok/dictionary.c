/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  dictionary.c - dictionary initialization and functions.
 *
 *  This program is part of a free implementation of the IEEE 1275-1994
 *  Standard for Boot (Initialization Configuration) Firmware.
 *
 *  Copyright (C) 2001-2026 Stefan Reinauer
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
#include <errno.h>
#include <strings.h>

#include "detok.h"

bool check_tok_seq = true;
static token_t *dictionary; /*  Initialize dynamically to accommodate AIX  */

static char *fcerror = "ferror";

char *lookup_token(u16 number)
{
	token_t *curr;

	for (curr = dictionary; curr != NULL; curr = curr->prev)
		if (curr->fcode == number)
			break;

	if (curr)
		return curr->name;

	return fcerror;
}

/* **************************************************************************
 *
 *      Function name:  link_token
 *      Synopsis:       Simply link a ready-made token-table entry to
 *                          the dictionary, without side-effects.
 *
 *      Inputs:
 *         Parameters:
 *             curr_token                  The token-table entry to link
 *         Local Static Variables:
 *             dictionary                  Pointer to the "tail" of the
 *                                             FCode-Tokens vocabulary.
 *
 *      Outputs:
 *         Returned Value:                 NONE
 *         Local Static Variables:
 *             dictionary                  Updated to point to the new entry.
 *
 **************************************************************************** */

void link_token(token_t *curr_token)
{
	curr_token->prev = dictionary;

	dictionary = curr_token;
}

/* **************************************************************************
 *
 *      Function name:  add_token
 *      Synopsis:       Add an entry to the FCode-Tokens vocabulary.
 *
 *      Inputs:
 *         Parameters:
 *             number                      Numeric value of the FCode token
 *             name                        Name of the function to display
 *         Global/Static Variables:
 *             check_tok_seq               TRUE = "Check Token Sequence"
 *                                             A retro-fit to accommodate
 *                                             adding Vendor FCodes
 *
 *      Outputs:
 *         Returned Value:                 NONE
 *         Global/Static Variables:
 *             last_defined_token          Updated to the given FCode token
 *         Memory Allocated
 *             For the new entry.
 *         When Freed?
 *             Never.  Retained for duration of the program.
 *
 *      Error Detection:
 *          Failure to allocate memory is a fatal error.
 *          If the given FCode token is not exactly one larger than the
 *              previous  last_defined_token , then there's something
 *              odd going on; print a remark to alert the user.  The
 *              value of  last_defined_token  will be used elsewhere
 *              for additional error-checking.
 *
 *      Process Explanation:
 *          The name field pointer is presumed to already point to a stable
 *              memory-space.
 *          Memory will be allocated for the entry itself; its fields will
 *              be entered and the pointer-to-the-tail-of-the-vocabulary
 *              will be updated to point to the new entry.
 *          Error-check and update  last_defined_token
 *
 **************************************************************************** */

void add_token(u16 number, char *name)
{
	token_t *curr;

	curr = malloc(sizeof(token_t));
	if (!curr) {
		printf("Out of memory while adding token.\n");
		exit(-ENOMEM);
	}

	curr->name = name;
	curr->fcode = number;

	link_token(curr);

	/*  Programs normally number their tokens from 0x800.  Below it,
	 *      a program redefines a standard token, which is out of the
	 *      sequence on purpose.
	 */
	if (check_tok_seq && number >= 0x800) {
		/*  Error-check, but not for first time.  */
		if ((number == last_defined_token + 1) || (last_defined_token == 0)) {
			last_defined_token = number;
		} else {
			if (number <= last_defined_token) {
				printremark("Warning:  New token # might overlap "
					    "previously assigned token #(s).");
			} else {
				printremark("Warning:  New token # out of sequence with "
					    "previously assigned token #(s).");
				/*  It's increasing; update it.  */
				last_defined_token = number;
			}
		}
	}
}

token_t detok_table[] = {
#define FCODE(tok, nam, kind) TOKEN_ENTRY(tok, nam),
#define FCODE_ALIAS(tok, nam, kind)
#include "fcodes.h"
#undef FCODE
#undef FCODE_ALIAS
};

static const int dictionary_indx_max = (sizeof(detok_table) / sizeof(token_t));

/*  The FCodes of Apple's Open Firmware (detok -m) that have no
 *      standard number, with the names its own dictionary gives them.
 */
static token_t mac_table[] = {
	TOKEN_ENTRY(MAC_CODE_S, "code,s"),
	TOKEN_ENTRY(MAC_LQBRANCH, "lb?branch"),
	TOKEN_ENTRY(MAC_LBRANCH, "lbbranch"),
#define PUSH(n) TOKEN_ENTRY(MAC_PUSHLOCALS + (n), "b(pushlocals)")
	PUSH(0),
	PUSH(1),
	PUSH(2),
	PUSH(3),
	PUSH(4),
	PUSH(5),
	PUSH(6),
	PUSH(7),
	PUSH(8),
#undef PUSH
#define LOCAL(n) TOKEN_ENTRY(MAC_LOCAL_FETCH + (n), "b(local@)")
	LOCAL(0),
	LOCAL(1),
	LOCAL(2),
	LOCAL(3),
	LOCAL(4),
	LOCAL(5),
	LOCAL(6),
	LOCAL(7),
#undef LOCAL
#define LOCAL(n) TOKEN_ENTRY(MAC_LOCAL_STORE + (n), "b(local!)")
	LOCAL(0),
	LOCAL(1),
	LOCAL(2),
	LOCAL(3),
	LOCAL(4),
	LOCAL(5),
	LOCAL(6),
	LOCAL(7),
#undef LOCAL
};

#define NEW_LONGS MAC_LQBRANCH, MAC_LBRANCH

static const struct mac_version mac_versions[] = {
	{ "0.992j", "Power Mac development ROMs", 0x430, 0x44f, NEW_LONGS, true },
	{ "1.0.5", "Power Mac 7500, 8600, 9500, Pippin", 0x431, 0x454, NEW_LONGS, true },
	{ "1.1.22", "only the names all versions have", 0, 0, NEW_LONGS, true },
	{ "2.0", "Power Mac 5400", 0x43c, 0x45f, NEW_LONGS, false },
	{ "2.0.1", "all but the PowerBook 3400", 0x43e, 0x462, NEW_LONGS, false },
	{ "2.0.1-3400", "PowerBook 3400", 0x43d, 0x461, NEW_LONGS, false },
	{ "2.0.2", "as 2.0.3", 0x43d, 0x461, NEW_LONGS, false },
	{ "2.0.3", "Power Mac 6500", 0x43d, 0x461, NEW_LONGS, false },
	{ "2.0f1", "Power Mac G3", 0x43e, 0x462, NEW_LONGS, false },
	{ "2.3", "as 2.4", 0x43e, 0x462, NEW_LONGS, false },
	{ "2.4", "Power Mac G3", 0x43e, 0x462, NEW_LONGS, false },
	{ "3", "Blue and White Power Mac G3", 0x438, 0x458, NEW_LONGS, false },
	{ "chrp-1.1b3", "CHRP machines", 0x431, 0x452, NEW_LONGS, false },
	{ "43p-140", "RS/6000 43P-140, tig97161", 0x432, 0x455, 0x55e, 0x55d, false },
	{ "43p-150", "RS/6000 43P-150, tcp09267", 0x431, 0x454, NEW_LONGS, false },
};

#define MAC_VERSIONS (sizeof(mac_versions) / sizeof(mac_versions[0]))

const struct mac_version *mac_version = NULL;

bool set_mac_version(const char *version)
{
	unsigned int indx;

	for (indx = 0; indx < MAC_VERSIONS; indx++)
		if (strcasecmp(version, mac_versions[indx].version) == 0) {
			mac_version = &mac_versions[indx];
			return true;
		}
	return false;
}

void list_mac_versions(void)
{
	unsigned int indx;

	for (indx = 0; indx < MAC_VERSIONS; indx++)
		printf("    %-12s%s\n", mac_versions[indx].version, mac_versions[indx].found_in);
}

static token_t *dictionary_reset_position;
static token_t *builtin_end; /*  The last of the built-in tokens  */

/* Only aliases that toke maps to the same number are safe in source. */
char *v2_alias(u16 number)
{
	static char *const names[] = {
#define FCODE(tok, nam, kind)
#define FCODE_ALIAS(tok, nam, kind)
#define V2_ALIAS(tok, nam, kind) [tok] = nam,
#include "fcodes.h"
#undef FCODE
#undef FCODE_ALIAS
	};

	return number < sizeof(names) / sizeof(names[0]) ? names[number] : NULL;
}

/* Tables D-1 and D-2 of Writing FCode 3.x Programs. The pictured
 * numeric words have different token numbers in FCode 3.x.
 */
static char *v2_listing_name(token_t *token)
{
	char *alias = v2_alias(token->fcode);

	switch (token->fcode) {
	case 0x097:
		return "#>";
	case 0x099:
		return "#";
	case 0x09a:
		return "#s";
	case 0x0c3:
		return "b(is)";
	default:
		return alias ? alias : token->name;
	}
}

static void mac_name(u16 number, char *name)
{
	token_t *curr = malloc(sizeof(token_t));

	if (!curr) {
		printf("Out of memory while adding token.\n");
		exit(-ENOMEM);
	}
	curr->name = name;
	curr->fcode = number;
	link_token(curr);
}

/*  The names of the tokens of one version (-M)  */
static void add_mac_version(void)
{
	/*  From 0x401, before and after  b(pushlocals)  moved to 0x407  */
	static char *const old_start[] = { "b(pushlocals)", "b(allot)", "(abort\")", "spin",
					   "spin-every",    "brpatch",	"blpatch" };
	static char *const new_start[] = { "b(allot)",	 "(abort\")", "spin",
					   "spin-every", "brpatch",   "blpatch" };
	/*  From  (gdoes) , in the same order in every version.  The
	 *      names of the three in the middle are not known.
	 */
	static char *const run[] = { "(gdoes)", "(val)",   "(i-val)",	"b<to>",   "b<to>1",
				     "(i-to)",	"(var)",   "(i-var)",	NULL,	   NULL,
				     NULL,	"(defer)", "(i-defer)", "(field)", "b<lit>",
				     "b<'>",	"{'}" };
	unsigned int indx;

	mac_name(0x400, "b(immediate)");
	if (mac_version->count_locals) {
		for (indx = 0; indx < sizeof(old_start) / sizeof(old_start[0]); indx++)
			mac_name(0x401 + indx, old_start[indx]);
	} else {
		for (indx = 0; indx < sizeof(new_start) / sizeof(new_start[0]); indx++)
			mac_name(0x401 + indx, new_start[indx]);
		for (indx = MAC_PUSHLOCALS; indx < MAC_LOCAL_FETCH; indx++)
			mac_name(indx, "b(pushlocals)");
	}
	for (indx = MAC_LOCAL_FETCH; indx < MAC_LOCAL_STORE; indx++)
		mac_name(indx, "b(local@)");
	for (indx = MAC_LOCAL_STORE; indx < MAC_LOCALS_END; indx++)
		mac_name(indx, "b(local!)");
	mac_name(mac_version->lqbranch, "lb?branch");
	mac_name(mac_version->lbranch, "lbbranch");
	if (mac_version->run) {
		for (indx = 0; indx < sizeof(run) / sizeof(run[0]); indx++)
			if (run[indx])
				mac_name(mac_version->run + indx, run[indx]);
		mac_name(mac_version->string, "b<\">");
	}
}

void init_dictionary(void)
{
	int indx;

	dictionary = &detok_table[dictionary_indx_max - 1];
	dictionary_reset_position = dictionary;

	for (indx = 1; indx < dictionary_indx_max; indx++) {
		if (fcode_v2)
			detok_table[indx].name = v2_listing_name(&detok_table[indx]);
		detok_table[indx].prev = &detok_table[indx - 1];
	}

	if (mac_version) {
		add_mac_version();
		dictionary_reset_position = dictionary;
	} else if (mac_fcode) {
		int count = sizeof(mac_table) / sizeof(token_t);

		mac_table[0].prev = dictionary;
		for (indx = 1; indx < count; indx++)
			mac_table[indx].prev = &mac_table[indx - 1];
		dictionary = &mac_table[count - 1];
		dictionary_reset_position = dictionary;
	}
	builtin_end = dictionary;
}

/*  The tokens the user added, the last added first  */
void added_tokens(void (*each)(u16 number, const char *name))
{
	token_t *curr;

	for (curr = dictionary; curr != NULL && curr != builtin_end; curr = curr->prev)
		each(curr->fcode, curr->name);
}

void reset_dictionary(void)
{
	token_t *next_t;

	next_t = dictionary;
	while (next_t != dictionary_reset_position) {
		next_t = dictionary->prev;
		free(dictionary->name);
		free(dictionary);
		dictionary = next_t;
	}
}

/*  If FCodes have been added by User, we need to update reset-position  */
void freeze_dictionary(void)
{
	dictionary_reset_position = dictionary;
}
