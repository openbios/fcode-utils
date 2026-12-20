/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  dictionary.c - dictionary initialization and functions.
 *
 *  This program is part of a free implementation of the IEEE 1275-1994
 *  Standard for Boot (Initialization Configuration) Firmware.
 *
 *  Copyright (C) 2001-2010 Stefan Reinauer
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

#include "detok.h"

bool check_tok_seq = true;
static token_t *dictionary;	/*  Initialize dynamically to accommodate AIX  */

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

void link_token( token_t *curr_token)
{
	curr_token->prev  = dictionary;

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
	curr->fcode=number;

	link_token( curr);

	/*  Programs normally number their tokens from 0x800.  Below it,
	 *      a program redefines a standard token, which is out of the
	 *      sequence on purpose.
	 */
	if (check_tok_seq && number >= 0x800) {
		/*  Error-check, but not for first time.  */
		if ((number == last_defined_token + 1)
		    || (last_defined_token == 0)) {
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
#define FCODE( tok, nam, kind)        TOKEN_ENTRY( tok, nam),
#define FCODE_ALIAS( tok, nam, kind)
#include "fcodes.h"
#undef FCODE
#undef FCODE_ALIAS
};

static const int dictionary_indx_max =
    (sizeof(detok_table) / sizeof(token_t));

/*  The FCodes of Apple's Open Firmware (detok -m) that have no
 *      standard number, with the names its own dictionary gives them.
 */
static token_t mac_table[] = {
	TOKEN_ENTRY(MAC_CODE_S, "code,s"),
	TOKEN_ENTRY(MAC_LQBRANCH, "lb?branch"),
	TOKEN_ENTRY(MAC_LBRANCH, "lbbranch"),
#define PUSH(n) TOKEN_ENTRY(MAC_PUSHLOCALS + (n), "b(pushlocals)")
	PUSH(0), PUSH(1), PUSH(2), PUSH(3), PUSH(4), PUSH(5), PUSH(6), PUSH(7),
	PUSH(8),
#undef PUSH
#define LOCAL(n) TOKEN_ENTRY(MAC_LOCAL_FETCH + (n), "b(local@)")
	LOCAL(0), LOCAL(1), LOCAL(2), LOCAL(3),
	LOCAL(4), LOCAL(5), LOCAL(6), LOCAL(7),
#undef LOCAL
#define LOCAL(n) TOKEN_ENTRY(MAC_LOCAL_STORE + (n), "b(local!)")
	LOCAL(0), LOCAL(1), LOCAL(2), LOCAL(3),
	LOCAL(4), LOCAL(5), LOCAL(6), LOCAL(7),
#undef LOCAL
};

static token_t *dictionary_reset_position;
static token_t *builtin_end;	/*  The last of the built-in tokens  */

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
	case 0x097: return "#>";
	case 0x099: return "#";
	case 0x09a: return "#s";
	case 0x0c3: return "b(is)";
	default: return alias ? alias : token->name;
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

	if (mac_fcode) {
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

	for (curr = dictionary; curr != NULL && curr != builtin_end;
	     curr = curr->prev)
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
