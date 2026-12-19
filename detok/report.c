/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  report.c - a report of the tokens an FCode block defines and uses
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
 *      With the  -r  option, detok prints after each FCode block:
 *
 *          the tokens the block defines, and how many of them are
 *              headerless, named or external
 *          tokens it defines more than once
 *          tokens it defines outside the range for programs, 0x800-0xfff
 *          tokens from the range for programs it uses without defining
 *          the FCodes it uses, with the number of uses, grouped as
 *              historical, vendor-unique, unassigned and standard
 *
 **************************************************************************** */

#include <stdio.h>
#include <string.h>

#include "detok.h"
#include "report.h"

#define FCODE_COUNT       0x1000
#define VENDOR_FIRST      0x600
#define PROGRAM_FIRST     0x800
#define LINE_WIDTH        72

bool show_report = false;

static unsigned int uses[FCODE_COUNT];
static unsigned char defined[FCODE_COUNT];   /*  Times defined, max. 255  */
static unsigned int defined_as[3];           /*  By  report_how  */

/*  FCodes the Standard lists as historical  */
#define FCODE( tok, nam, kind)        kind( tok)
#define FCODE_ALIAS( tok, nam, kind)
#define BUILTIN_FCODE( tok)
#define BI_FCODE_VALUE( tok)
#define BI_FCODE_VRBLE( tok)
#define BI_FCODE_DEFER( tok)
#define BI_FCODE_CONST( tok)
#define OBSOLETE_FCODE( tok)          tok,
#define OBSOLETE_VALUE( tok)          tok,
static const u16 historical[] = {
#include "fcodes.h"
};
#undef FCODE
#undef FCODE_ALIAS

/*  FCodes the Standard assigns  */
#define FCODE( tok, nam, kind)        tok,
#define FCODE_ALIAS( tok, nam, kind)
static const u16 assigned[] = {
#include "fcodes.h"
};
#undef FCODE
#undef FCODE_ALIAS

static bool in_list(u16 number, const u16 *list, size_t len)
{
	size_t indx;

	for (indx = 0; indx < len; indx++)
		if (list[indx] == number)
			return true;
	return false;
}

void report_reset(void)
{
	memset(uses, 0, sizeof(uses));
	memset(defined, 0, sizeof(defined));
	memset(defined_as, 0, sizeof(defined_as));
}

void report_use(u16 number)
{
	if (number < FCODE_COUNT)
		uses[number]++;
}

void report_define(u16 number, enum report_how how)
{
	char line[128];

	if (number >= FCODE_COUNT)
		return;
	defined_as[how]++;
	if (defined[number] < 255)
		defined[number]++;
	if (!show_report)
		return;

	if (defined[number] == 2) {
		snprintf(line, sizeof(line),
			 "Token 0x%03x is defined again.", number);
		printremark(line);
	}
	if (number < PROGRAM_FIRST) {
		snprintf(line, sizeof(line),
			 "Token 0x%03x is defined outside the range "
			 "for programs.", number);
		printremark(line);
	}
}

/*  Print the entries of a list as lines of the report  */
struct list_line {
	char text[LINE_WIDTH + 64];
	size_t len;
};

static void list_add(struct list_line *ll, const char *entry)
{
	size_t elen = strlen(entry);

	if ((ll->len > 0) && (ll->len + 2 + elen > LINE_WIDTH)) {
		printremark(ll->text);
		ll->len = 0;
	}
	if (ll->len == 0) {
		ll->len = snprintf(ll->text, sizeof(ll->text), "    %s", entry);
	} else {
		ll->len += snprintf(ll->text + ll->len,
				    sizeof(ll->text) - ll->len, "  %s", entry);
	}
	if (ll->len >= sizeof(ll->text))
		ll->len = sizeof(ll->text) - 1;
}

static void list_end(struct list_line *ll)
{
	if (ll->len > 0)
		printremark(ll->text);
	ll->len = 0;
}

enum category { HISTORICAL, VENDOR, UNASSIGNED, STANDARD, CATEGORIES };

static enum category category_of(u16 number)
{
	if (number >= VENDOR_FIRST)
		return VENDOR;
	if (in_list(number, historical,
		    sizeof(historical) / sizeof(historical[0])))
		return HISTORICAL;
	if (in_list(number, assigned, sizeof(assigned) / sizeof(assigned[0])))
		return STANDARD;
	return UNASSIGNED;
}

/*  Which tokens  print_numbers()  lists  */
enum number_list { TWICE, OUTSIDE, UNDEFINED };

static bool in_number_list(unsigned int number, enum number_list which)
{
	switch (which) {
	case TWICE:
		return defined[number] > 1;
	case OUTSIDE:
		return defined[number] && (number < PROGRAM_FIRST);
	case UNDEFINED:
		return uses[number] && !defined[number]
		    && (number >= PROGRAM_FIRST);
	}
	return false;
}

static void print_numbers(const char *title, enum number_list which)
{
	struct list_line ll = { "", 0 };
	unsigned int number;
	bool have_title = false;
	char entry[16];

	for (number = 0; number < FCODE_COUNT; number++) {
		if (!in_number_list(number, which))
			continue;
		if (!have_title) {
			printremark((char *) title);
			have_title = true;
		}
		snprintf(entry, sizeof(entry), "0x%03x", number);
		list_add(&ll, entry);
	}
	list_end(&ll);
}

void report_print(void)
{
	static const char *titles[CATEGORIES] = {
		"Historical FCodes used",
		"Vendor-unique FCodes used",
		"Unassigned FCodes used",
		"Standard FCodes used",
	};
	char line[LINE_WIDTH + 64];
	struct list_line ll = { "", 0 };
	unsigned int number, first = 0, last = 0, count = 0;
	int cat;

	if (!show_report)
		return;

	printremark("Token report:");

	for (number = 0; number < FCODE_COUNT; number++) {
		if (defined[number]) {
			if (count == 0)
				first = number;
			last = number;
			count++;
		}
	}
	if (count == 0) {
		printremark("  No tokens defined.");
	} else {
		unsigned int defs = defined_as[REPORT_HEADERLESS]
		    + defined_as[REPORT_NAMED] + defined_as[REPORT_EXTERNAL];

		snprintf(line, sizeof(line),
			 "  %u token%s defined from 0x%03x to 0x%03x",
			 count, count == 1 ? "" : "s", first, last);
		printremark(line);
		snprintf(line, sizeof(line),
			 "  %u definition%s:  %u headerless, %u named, "
			 "%u external", defs, defs == 1 ? "" : "s",
			 defined_as[REPORT_HEADERLESS],
			 defined_as[REPORT_NAMED], defined_as[REPORT_EXTERNAL]);
		printremark(line);
	}

	print_numbers("  Defined more than once:", TWICE);
	print_numbers("  Defined outside the range for programs:", OUTSIDE);
	print_numbers("  Used but not defined:", UNDEFINED);

	for (cat = 0; cat < CATEGORIES; cat++) {
		unsigned int kinds = 0, times = 0;

		for (number = 0; number < PROGRAM_FIRST; number++) {
			if (uses[number] && (category_of(number) == cat)) {
				kinds++;
				times += uses[number];
			}
		}
		if (kinds == 0)
			continue;
		snprintf(line, sizeof(line), "  %s:  %u, %u time%s",
			 titles[cat], kinds, times, times == 1 ? "" : "s");
		printremark(line);
		for (number = 0; number < PROGRAM_FIRST; number++) {
			if (uses[number] && (category_of(number) == cat)) {
				char entry[64];
				char *name = lookup_token(number);

				if (strcmp(name, "ferror") == 0) {
					snprintf(entry, sizeof(entry),
						 "0x%03x(%u)", number,
						 uses[number]);
				} else {
					snprintf(entry, sizeof(entry), "%s(%u)",
						 name, uses[number]);
				}
				list_add(&ll, entry);
			}
		}
		list_end(&ll);
	}
}
