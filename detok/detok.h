#ifndef _UTILS_DETOK_DETOK_H
#define _UTILS_DETOK_DETOK_H

/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  detok.h - detokenizer base macros.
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

#include "types.h"

/*  Structure of an entry in a token-table
 *  Consists of:
 *      (1)  Name of the token
 *      (2)  FCode of the token
 *      (3)  Link-pointer to previous entry.
 */

typedef struct token {
	char *name;
	u16 fcode;
	struct token *prev;
} token_t;

/*  Macro for creating an entry in a token-table data-array  */
#define TOKEN_ENTRY(num, name) { name, (u16) num, (token_t *) NULL }

/*  In the FCode of Apple's Open Firmware (detok -m), this byte comes
 *      before a 16-bit FCode number.  It is not assigned in IEEE 1275.
 */
#define MAC_FCODE16 0xf4

/*  FCodes of Apple's Open Firmware with no standard number  */
#define MAC_CODE_S   0x0f8 /*  code,s:  32-bit length, machine code  */
#define MAC_LQBRANCH 0x3fe /*  lb?branch:  16-bit offset  */
#define MAC_LBRANCH  0x3ff /*  lbbranch:  16-bit offset  */

/*  Local variables of Apple's Open Firmware:  b(pushlocals) begins
 *      them;  the seven tokens after it begin them and take 1 to 8 of
 *      them from the stack.  Eight tokens each fetch and store local
 *      0 to 7.  The kernel names only the first of each group.
 */
#define MAC_PUSHLOCALS	 0x407
#define MAC_COUNT_LOCALS 0x401 /*  b(pushlocals) of old versions  */
#define MAC_LOCAL_FETCH	 0x410
#define MAC_LOCAL_STORE	 0x418
#define MAC_LOCALS_END	 0x420

/*  Older versions of Apple's Open Firmware, and firmware related to it
 *      (detok -M).  Their kernels do not name these tokens.  They have no
 *      16-bit FCode numbers and no  code,s .
 */
struct mac_version {
	const char *version;
	const char *found_in;
	u16 run;	   /*  Number of  (gdoes) ;  others follow it  */
	u16 string;	   /*  Number of  b<">   */
	u16 lqbranch;	   /*  Number of  lb?branch  */
	u16 lbranch;	   /*  Number of  lbbranch  */
	bool count_locals; /*  b(pushlocals) is 0x401 and a byte, the count  */
};

/*  Prototypes for functions exported from
 *   detok.c  decode.c  printformats.c  pcihdr.c  and  dictionary.c
 */

void link_token(token_t *curr_token);
void add_token(u16 number, char *name);
void init_dictionary(void);
bool set_mac_version(const char *version);
void list_mac_versions(void);
void reset_dictionary(void);
void freeze_dictionary(void);
void added_tokens(void (*each)(u16 number, const char *name));
char *lookup_token(u16 number);
char *v2_alias(u16 number);

void detokenize(void);

void printremark(char *str);

int handle_pci_header(u8 *data_ptr, int avail);
void handle_pci_filler(u8 *filler_ptr);
bool is_pci_filler(u8 *filler_ptr, u8 fill);

/*  External declarations for variables defined in or used by
 *   detok.c  decode.c  printformats.c  pcihdr.c  and  dictionary.c
 */
extern bool verbose;
extern bool decode_all;
extern bool show_linenumbers;
extern bool show_offsets;
extern bool use_tabs;
extern bool ignore_length;
extern bool fcode_v2;
extern bool mac_fcode;
extern const struct mac_version *mac_version; /*  NULL without -M  */

extern bool check_tok_seq;

extern u16 fcode;
extern bool offs16;
extern bool end_found;
extern unsigned int linenum;

extern u8 *pci_image_end;
extern bool pci_last_image;
extern bool pci_no_fcode;
extern unsigned int token_streampos;
extern u16 last_defined_token;

#endif /*  _UTILS_DETOK_DETOK_H    */
