/*
 *                     OpenBIOS - free your system!
 *                         ( FCode tokenizer )
 *
 *  macros.c - macro initialization and functions.
 *
 *  This program is part of a free implementation of the IEEE 1275-1994
 *  Standard for Boot (Initialization Configuration) Firmware.
 *
 *  Copyright (C) 2001-2026 by Stefan Reinauer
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

/* **************************************************************************
 *
 *      Support functions for the  MACROS  vocabulary, implemented
 *          as a TIC-Headerlist type of data structure, and linked in
 *          to the Global Vocabulary.
 *
 **************************************************************************** */

/* **************************************************************************
 *
 *      Functions Exported:
 *          init_macros             Initialize the link-pointers in the
 *                                      initial "Built-In" portion of
 *                                      the  macros  vocabulary
 *          add_user_macro          Add an entry to the  macros  vocabulary
 *          skip_user_macro         Consume a Macro definition if Ignoring
 *
 **************************************************************************** */

#include <stdio.h>
#include <stdlib.h>
#if defined(__linux__) && !defined(__USE_BSD)
#define __USE_BSD
#endif
#include <string.h>
#include <errno.h>

#include "macros.h"
#include "errhandler.h"
#include "ticvocab.h"
#include "stream.h"
#include "scanner.h"
#include "dictionary.h"
#include "devnode.h"

/* **************************************************************************
 *
 *              Internal Static Variables
 *          macros_tbl                    Initial array of "Built-In" Macros
 *          number_of_builtin_macros      Number of "Built-In" Macro entries.
 *
 **************************************************************************** */

/* **************************************************************************
 *
 *      Revision History:
 *          Thu, 27 Oct 2005 by David L. Paktor
 *              Identify the macros that resolve to a single word.
 *              Remove them from here and enter them as synonymous entries
 *                  in the Tokens, Specials or Shared-words vocabularies.
 *          Wed, 30 Nov 2005 by David L. Paktor
 *              Allow user-definition of macros.
 *          Fri, 06 Jan 2006 by David L. Paktor
 *              Re-define the Macros as a TIC-Headerlist, and make them
 *                  part of the Global Vocabulary
 *
 **************************************************************************** */

/* **************************************************************************
 *
 *     The Macros that are being evaluated, the innermost first.
 *
 *     A Macro is evaluated from a copy of its text, because its text may
 *         delete the Macro, as with  fcode-end , finish-device  or
 *          reset-symbols .  For the same reason  entry  is not looked
 *         into, but only compared, together with the text.
 *
 **************************************************************************** */

typedef struct active_macro {
	struct active_macro *next;
	tic_hdr_t *entry;
	char *name;
	char *text;
	char *ifile_name; /*  The value of  iname  where it was invoked  */
} active_macro_t;

static active_macro_t *active_macros = NULL;

/*  Called by  pop_source()  when the end of the Macro is reached  */
static void end_of_macro(_PTR param)
{
	active_macro_t *done = (active_macro_t *) param;

	active_macros = done->next;
	free(done->name);
	free(done->text);
	free(done);
}

/* **************************************************************************
 *
 *      Function name:  current_macro
 *      Synopsis:       Name of the user-defined Macro being evaluated, for
 *                          messages;  NULL if there is none, or if the
 *                          current input is a file that it loads.
 *
 **************************************************************************** */

const char *current_macro(void)
{
	if (active_macros != NULL && active_macros->ifile_name == iname)
		return active_macros->name;
	return NULL;
}

/* **************************************************************************
 *
 *      Function name:  eval_mac_string
 *      Synopsis:       Function that goes into FUNCT field of a TIC-entry
 *                      in the Macros list.  Protect against recursion.
 *
 *      Inputs:
 *         Parameters:
 *             pfield              Param field of the TIC-entry
 *         Global Variables:
 *             statbuf             The name of the Macro
 *             tic_found           The TIC-entry that has just been found;
 *                                     it's the entry for this Macro.
 *
 *      Outputs:
 *         Returned Value:         NONE
 *         Global Variables:
 *             report_multiline    Cleared to FALSE
 *         Local Static Variables:
 *             active_macros       This Macro is added
 *
 *      Error Detection:
 *          ERROR if the Macro is being evaluated already
 *
 *      Process Explanation:
 *          The text becomes the input source.  When it has been consumed,
 *              pop_source()  calls  end_of_macro()  and goes back to
 *              the previous source.
 *          The multi-line warning flag is kept by  push_source()
 *          This Tokenizer does not have the early-binding characterisitics
 *              of FORTH; its Macros are strings, evaluated when invoked
 *              rather than when they are defined.  A reference to a name
 *              that matches the macro would cause recursion, possibly
 *              infinite.  We will not allow that.
 *
 **************************************************************************** */

static void eval_mac_string(tic_param_t pfield)
{
	active_macro_t *macro;

	for (macro = active_macros; macro != NULL; macro = macro->next) {
		if (macro->entry == tic_found && strcmp(macro->text, pfield.chr_ptr) == 0) {
			tokenization_error(TKERROR, "Recursive invocation of macro named %s\n",
					   statbuf);
			return;
		}
	}

	macro = safe_malloc(sizeof(active_macro_t), "evaluating a macro");
	macro->next = active_macros;
	macro->entry = tic_found;
	macro->name = strdup(statbuf);
	macro->text = strdup(pfield.chr_ptr);
	macro->ifile_name = iname;
	active_macros = macro;

	push_source(end_of_macro, macro, false);
	report_multiline = false; /*  Must be done AFTER call to push_source()
				   *      because  report_multiline  is part of
				   *      the state that  push_source()  saves.
				   */
	init_inbuf(macro->text, strlen(macro->text));
}

/* **************************************************************************
 *
 *     Builtin Macros do not need Recursion Error Detection.
 *     Intermediate routine to convert parameter type.
 *
 **************************************************************************** */
static void eval_builtin_mac(tic_param_t pfield)
{
	eval_string(pfield.chr_ptr);
}
/* **************************************************************************
 *
 *      Make a macro, because we might eliminate this layer later on.
 *
 **************************************************************************** */
#define EVAL_MAC_FUNC	 eval_mac_string
#define BUILTIN_MAC_FUNC eval_builtin_mac

/* **************************************************************************
 *
 *      Initialization macro definition
 *
 **************************************************************************** */

#define BUILTIN_MACRO(nam, alias) BUILTIN_MAC_TIC(nam, BUILTIN_MAC_FUNC, alias)

static tic_mac_hdr_t macros_tbl[] = {
	BUILTIN_MACRO("(.)", "dup abs <# u#s swap sign u#>"),

	BUILTIN_MACRO("?", "@ ."),
	BUILTIN_MACRO("1+", "1 +"),
	BUILTIN_MACRO("1-", "1 -"),
	BUILTIN_MACRO("2+", "2 +"),
	BUILTIN_MACRO("2-", "2 -"),

	BUILTIN_MACRO("accept", "span @ -rot expect span @ swap span !"),
	BUILTIN_MACRO("allot", "0 max 0 ?do 0 c, loop"),
	BUILTIN_MACRO("blank", "bl fill"),
	BUILTIN_MACRO("carret", "h# d"),
	BUILTIN_MACRO(".d", "base @ swap h# a base ! . base !"),

	/*  Note:  The Standard gives:  ">r over r@ + swap r@ - rot r>"
	 *      as its example of the macro for  decode-bytes
	 *      But here's one that does the same thing without
	 *      using return-stack operations.  And it's one step
	 *      shorter, into the bargain!
	 */
	BUILTIN_MACRO("decode-bytes", "tuck - -rot 2dup + swap 2swap rot"),

	BUILTIN_MACRO("3drop", "drop 2drop"),
	BUILTIN_MACRO("3dup", "2 pick 2 pick 2 pick"),
	BUILTIN_MACRO("erase", "0 fill"),
	BUILTIN_MACRO(".h", "base @ swap h# 10 base ! . base !"),
	BUILTIN_MACRO("linefeed", "h# a"),

	BUILTIN_MACRO("s.", "(.) type space"),
	BUILTIN_MACRO("space", "bl emit"),
	BUILTIN_MACRO("spaces", "0 max 0 ?do space loop"),
	BUILTIN_MACRO("(u.)", "<# u#s u#>"),
	BUILTIN_MACRO("?leave", "if leave then"),
};

static const int number_of_builtin_macros = sizeof(macros_tbl) / sizeof(tic_mac_hdr_t);

/* **************************************************************************
 *
 *      Function name:  init_macros
 *      Synopsis:       Initialize the link-pointers in the "Built-In"
 *                          portion of the  macros  vocabulary, dynamically.
 *
 *      Inputs:
 *         Parameters:
 *             tic_vocab_ptr                 Pointer to Global Vocab Pointer
 *         Global Variables:
 *             macros_tbl                    Initial "Built-In" Macros array
 *             number_of_builtin_macros      Number of "Built-In" Macro entries
 *
 *      Outputs:
 *         Returned Value:          NONE
 *         Global Variables:
 *             The link-fields of the initial "Built-In" Macros array entries
 *                  will be filled in.
 *         Supplied Pointers:
 *             *tic_vocab_ptr                Updated to "tail" of Macros array
 *
 **************************************************************************** */

void init_macros(tic_hdr_t **tic_vocab_ptr)
{
	init_tic_vocab((tic_hdr_t *) macros_tbl, number_of_builtin_macros, tic_vocab_ptr);
}

/* **************************************************************************
 *
 *      Function name:  print_if_mac_err
 *      Synopsis:       Report a user-macro definition error, if so be.
 *
 *      Inputs:
 *         Parameters:
 *             failure             TRUE if error was detected
 *             func_cpy            STRDUP() of function name, for error message
 *
 *      Outputs:
 *         Returned Value:         NONE
 *         Memory Freed
 *             Contents of func_cpy, error or not.
 *         Printout:
 *             Error message, if  failure  is TRUE.
 *
 **************************************************************************** */
static void print_if_mac_err(bool failure, char *func_cpy)
{
	if (failure) {
		tokenization_error(TKERROR,
				   "%s directive expects name and definition on the same line\n",
				   strupr(func_cpy));
	}
	free(func_cpy);
}

/* **************************************************************************
 *
 *      Function name:  add_user_macro
 *      Synopsis:       Parse input and add a user-defined Macro.
 *
 *      Associated Tokenizer directive:        [MACRO]
 *
 *      Inputs:
 *         Parameters:                 NONE
 *         Global Variables:
 *             pc                      Input-source Scanning pointer
 *             statbuf                 Symbol retrieved from input stream.
 *             in_tokz_esc             TRUE if in "Tokenizer-Escape" mode
 *             current_definitions     Pointer to Current Vocabulary pointer,
 *                                         either Global or Current Device-Node
 *             tokz_esc_vocab         "Tokenizer Escape" Vocab pointer
 *
 *      Outputs:
 *         Returned Value:            NONE
 *         Global Variables:
 *             *current_definitions   { One of these will point  }
 *             tokz_esc_vocab         {     to the new entry     }
 *         Memory Allocated:
 *             Copy of directive, for error message
 *             Copy of Macro name
 *             Copy of Macro body
 *             Memory for the new entry will be allocated by support routine.
 *         When Freed?
 *             Copy of directive:  When error might be reported.
 *             Macro name, body and entry:  Upon end of tokenization, or when
 *                 RESET-SYMBOLS is issued in the same mode and Scope as when
 *                 the Macro was defined.
 *
 *      Error Detection:
 *          At least two words in the input stream are expected to be on
 *              the same line as the directive.  The  get_word_in_line()
 *              and  get_rest_of_line()  routines will check for that;
 *              we will issue the Error Message for either condition.
 *          Check if the Macro name is a duplicate; warn_if_duplicate()
 *              routine will issue message.
 *
 *      Process Explanation:
 *          We start just after the directive has been recognized.
 *          Get one word in line -- this is the macro name
 *          Get input to end of line.  This is the "body" of the macro.
 *          Add the Macro to the Current vocab, using support routine.
 *          Set the definer field to MACRO_DEF and the Function to the
 *              same one that's used for the built-in macros.
 *          User-defined Macros may need to be processed while ignoring
 *              (because they might include conditional-operators, etc.)
 *              We will set the ign_func the same as the active function.
 *
 *      To be considered:
 *          Do we want to do further filtration?
 *              Remove comments?
 *              Compress whitespace?
 *              Allow backslash at end of line to continue to next line?
 *
 *      Extraneous Remarks:
 *          The scope of User-Macro definitions will follow the same rules
 *              as all other definition types:  if Device-Definitions are
 *              in effect, the scope of the new Macro definition will be
 *              confined to the current Device-Node; if Global-Definitions
 *              are in effect when it is defined, its scope will be Global;
 *              if it was declared when we were in "Tokenizer Escape" mode,
 *              then its scope will be limited to "Tokenizer Escape" mode.
 *
 **************************************************************************** */

/*  This pointer is exported to this file only  */
extern tic_hdr_t *tokz_esc_vocab;

void add_user_macro(tic_param_t pfield)
{
	(void) pfield;
	char *macroname;
	char *macrobody;
	bool failure = true;

	/*  Copy of function name, for error message  */
	char *func_cpy = strdup(statbuf);

	if (get_word_in_line(NULL)) {
		/*  This is the Macro name  */
		macroname = strdup(statbuf);

		if (!get_rest_of_line()) {
			/*  No body on line  */
			free(macroname);

		} else {
			/*  We have valid Macro body on line  */
			int mac_body_len = 0;

			tic_hdr_t **target_vocab = current_definitions;
			if (in_tokz_esc)
				target_vocab = &tokz_esc_vocab;

			/*  Tack on a new-line, so that a remark will appear
			 *      to be properly terminated.   This might trigger
			 *      an undeserved multi-line warning if the Macro
			 *      is an improperly terminated quote; we will work
			 *      around that problem by temporarily suspending
			 *      multi-line warnings during macro processing.
			 */
			strcat(statbuf, "\n");
			macrobody = strdup(statbuf);
			mac_body_len = strlen(macrobody);

			add_tic_entry(macroname, EVAL_MAC_FUNC, (TIC_P_DEFLT_TYPE) macrobody,
				      MACRO_DEF, mac_body_len, false, EVAL_MAC_FUNC, target_vocab);
			failure = false;
		}
	}

	print_if_mac_err(failure, func_cpy);
}

/* **************************************************************************
 *
 *      Function name:  skip_user_macro
 *      Synopsis:       Consume the text of a user-defined Macro from the
 *                          Input Stream, with no processing.  (Called when
 *                          a user-Macro definer occurs in a segment that
 *                          is being Ignored.)
 *
 *      Inputs:
 *         Parameters:
 *             pfield             "Parameter field" pointer, to satisfy
 *                                    the calling convention, but not used
 *         Global Variables:
 *             statbuf            Word currently being processed.
 *
 *      Outputs:
 *         Returned Value:        NONE
 *
 *      Error Detection:
 *          At least two words in the input stream are expected to be on
 *              the same line as the user-Macro definer, same as when the
 *              directives occurs in a segment that is not being Ignored.
 *              The  get_word_in_line()  and  get_rest_of_line()  routines
 *              will check for condition., we will issue the Error Message.
 *
 *      Process Explanation:
 *          We need to protect against the case of a macro-definition that
 *              invokes a directive that alters Conditional processing...
 *
 **************************************************************************** */
void skip_user_macro(tic_param_t pfield)
{
	bool failure = true;
	char *func_cpy = strdup(statbuf);
	if (get_word_in_line(NULL)) {
		if (get_rest_of_line()) {
			failure = false;
		}
	}

	print_if_mac_err(failure, func_cpy);
}
