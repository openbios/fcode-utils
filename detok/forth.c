/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  forth.c - print FCode as Forth source that toke turns back into the
 *            same bytes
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
 *      With the  -s  option, detok prints Forth source instead of its
 *          usual listing.  Tokenizing that source with toke gives the
 *          same bytes as the input, except where a remark in the
 *          output says otherwise.
 *
 *      Each FCode block is first decoded into a list of operations.
 *          The branches in each colon definition, and in the code
 *          between definitions, become  if  else  then  begin  while
 *          repeat  until  again  do  ?do  loop  +loop  leave  case  of
 *          endof  and  endcase  if their offsets are exactly the ones
 *          toke gives those words; otherwise all branches there are
 *          printed as FCodes, with their offsets as bytes.
 *
 *      Tokens are printed by name where toke finds the same token
 *          under that name.  Otherwise they are written with
 *          emit-fcode, and anything else that has no Forth form with
 *          emit-byte, in  tokenizer[ ... ]tokenizer .
 *
 *      PCI images get  pci-header  and the directives for its fields,
 *          where those can express them, and are written byte by byte
 *          where they cannot.
 *
 **************************************************************************** */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

#include "detok.h"
#include "stream.h"
#include "checksum.h"
#include "pcihdr.h"
#include "forth.h"

bool forth_output = false;

#define FCODE_COUNT     0x1000
#define PROGRAM_FIRST   0x800
#define LINE_WIDTH      72

/* **************************************************************************
 *
 *      The standard FCodes, from shared/fcodes.h
 *
 **************************************************************************** */

enum std_kind { STD_NONE, STD_PLAIN, STD_VALUE, STD_DEFER, STD_OTHER };

#define FCODE( tok, nam, kind)        { tok, nam, kind##_KIND },
#define FCODE_ALIAS( tok, nam, kind)
#define BUILTIN_FCODE_KIND      STD_PLAIN
#define BI_FCODE_VALUE_KIND     STD_VALUE
#define BI_FCODE_VRBLE_KIND     STD_OTHER
#define BI_FCODE_DEFER_KIND     STD_DEFER
#define BI_FCODE_CONST_KIND     STD_OTHER
#define OBSOLETE_FCODE_KIND     STD_PLAIN
#define OBSOLETE_VALUE_KIND     STD_VALUE
static const struct {
	u16 number;
	const char *name;
	enum std_kind kind;
} std_fcodes[] = {
#include "fcodes.h"
};
#undef FCODE
#undef FCODE_ALIAS

static const char *std_names[FCODE_COUNT];
static enum std_kind std_kinds[FCODE_COUNT];

static void init_std_fcodes(void)
{
	size_t indx;

	if (std_names[0] != NULL)
		return;
	for (indx = 0; indx < sizeof(std_fcodes) / sizeof(std_fcodes[0]);
	     indx++) {
		u16 number = std_fcodes[indx].number;
		const char *alias = fcode_v2 ? v2_alias(number) : NULL;

		std_names[number] = alias ? alias : std_fcodes[indx].name;
		std_kinds[number] = std_fcodes[indx].kind;
	}
}

/*  FCodes with a special meaning for the decoder  */
#define FC_END0         0x000
#define FC_LIT          0x010
#define FC_TICK         0x011
#define FC_STRING       0x012
#define FC_BBRANCH      0x013
#define FC_QBRANCH      0x014
#define FC_LOOP         0x015
#define FC_PLOOP        0x016
#define FC_DO           0x017
#define FC_QDO          0x018
#define FC_LEAVE        0x01b
#define FC_OF           0x01c
#define FC_MARK         0x0b1
#define FC_RESOLVE      0x0b2
#define FC_NEW_TOKEN    0x0b5
#define FC_NAMED_TOKEN  0x0b6
#define FC_COLON        0x0b7
#define FC_VALUE        0x0b8
#define FC_VARIABLE     0x0b9
#define FC_CONSTANT     0x0ba
#define FC_CREATE       0x0bb
#define FC_DEFER        0x0bc
#define FC_BUFFER       0x0bd
#define FC_FIELD        0x0be
#define FC_SEMICOLON    0x0c2
#define FC_TO           0x0c3
#define FC_CASE         0x0c4
#define FC_ENDCASE      0x0c5
#define FC_ENDOF        0x0c6
#define FC_OFFSET16     0x0cc
#define FC_EXT_TOKEN    0x0ca
#define FC_START0       0x0f0
#define FC_START1       0x0f1
#define FC_START2       0x0f2
#define FC_START4       0x0f3
#define FC_VERSION1     0x0fd
#define FC_END1         0x0ff
#define FC_I            0x019
#define FC_J            0x01a
#define FC_UNLOOP       0x089
#define FC_INSTANCE     0x0c0
#define FC_EXIT         0x033
#define FC_NEW_DEVICE   0x11f
#define FC_FINISH_DEV   0x127

static bool is_starter(u16 fc)
{
	return (fc >= FC_START0 && fc <= FC_START4) || (fc == FC_VERSION1);
}

static const char *starter_name(u16 fc)
{
	switch (fc) {
	case FC_START0:
		return "start0";
	case FC_START1:
		return "start1";
	case FC_START2:
		return "start2";
	case FC_START4:
		return "start4";
	}
	return "version1";
}

static bool is_branch(u16 fc)
{
	switch (fc) {
	case FC_BBRANCH:
	case FC_QBRANCH:
	case FC_LOOP:
	case FC_PLOOP:
	case FC_DO:
	case FC_QDO:
	case FC_OF:
	case FC_ENDOF:
		return true;
	}
	return false;
}

static bool is_control(u16 fc)
{
	return is_branch(fc) || fc == FC_LEAVE || fc == FC_MARK
	    || fc == FC_RESOLVE || fc == FC_CASE || fc == FC_ENDCASE;
}

static bool is_definer(u16 fc)
{
	return fc >= FC_COLON && fc <= FC_FIELD;
}

static const char *definer_word(u16 fc)
{
	switch (fc) {
	case FC_COLON:
		return ":";
	case FC_VALUE:
		return "value";
	case FC_VARIABLE:
		return "variable";
	case FC_CONSTANT:
		return "constant";
	case FC_CREATE:
		return "create";
	case FC_DEFER:
		return "defer";
	case FC_BUFFER:
		return "buffer:";
	}
	return "field";
}

/* **************************************************************************
 *
 *      The input
 *
 **************************************************************************** */

static const u8 *in;		/*  The whole file  */
static unsigned int in_len;

static unsigned int le16(unsigned int pos)
{
	return in[pos] | (in[pos + 1] << 8);
}

static unsigned int be16(unsigned int pos)
{
	return (in[pos] << 8) | in[pos + 1];
}

static u32 be32(unsigned int pos)
{
	return ((u32) in[pos] << 24) | ((u32) in[pos + 1] << 16)
	    | ((u32) in[pos + 2] << 8) | in[pos + 3];
}

/* **************************************************************************
 *
 *      The output:  words separated by blanks, lines no longer than
 *          LINE_WIDTH where possible, indented by three blanks for
 *          each level.
 *
 **************************************************************************** */

static int column;
static int indent;

static void out_newline(void)
{
	if (column > 0)
		printf("\n");
	column = 0;
}

static void out_word(const char *word)
{
	int len = strlen(word);

	if (column > 0 && column + 1 + len > LINE_WIDTH)
		out_newline();
	if (column == 0) {
		int i;
		for (i = 0; i < indent; i++)
			printf("%s", use_tabs ? "\t" : "   ");
		column = indent * (use_tabs ? 8 : 3);
	} else {
		printf(" ");
		column++;
	}
	printf("%s", word);
	column += len;
}

/*  A word on a line of its own  */
static void out_line(const char *word)
{
	out_newline();
	out_word(word);
	out_newline();
}

static void out_remark(const char *text)
{
	out_newline();
	printf("\\  %s\n", text);
}

/*  Bytes, written by  emit-byte  */
static void out_bytes(unsigned int pos, unsigned int len)
{
	unsigned int indx;
	char word[8];

	if (len == 0)
		return;
	out_word("tokenizer[");
	for (indx = 0; indx < len; indx++) {
		snprintf(word, sizeof(word), "%x", in[pos + indx]);
		out_word(word);
		out_word("emit-byte");
	}
	out_word("]tokenizer");
}

/*  A token, written by  emit-fcode  */
static void out_emit_fcode(u16 number)
{
	char word[8];

	snprintf(word, sizeof(word), "%x", number);
	out_word("tokenizer[");
	out_word(word);
	/*  toke does not emit-fcode 0  */
	out_word(number == 0 ? "emit-byte" : "emit-fcode");
	out_word("]tokenizer");
}

/* **************************************************************************
 *
 *      The tokens a program defines, and which of them toke can find
 *          by name.  As in toke, new-device starts a vocabulary in
 *          which the definitions made before are not found, and
 *          finish-device returns to the one before.
 *
 **************************************************************************** */

enum prog_kind { PK_NONE, PK_COLON, PK_VALUE, PK_DEFER, PK_OTHER };

struct definition {
	char *name;
	u16 number;
	int level;		/*  Of new-device  */
	bool alive;
};

static struct definition *defs;
static int defs_count, defs_max;
static int level;		/*  Depth of new-device  */
static enum prog_kind prog_kinds[FCODE_COUNT];
static bool assigned[FCODE_COUNT];	/*  Since the last fcode-reset  */
static unsigned int next_number;	/*  The number toke assigns next  */
static int header_mode;		/*  0 headerless, 1 headers, 2 external  */
static bool last_image;		/*  toke's setting for the next image  */
static unsigned int image_rev;	/*  toke's setting for pci-revision  */

static void reset_definitions(void)
{
	int indx;

	for (indx = 0; indx < defs_count; indx++)
		free(defs[indx].name);
	defs_count = 0;
	level = 0;
	memset(prog_kinds, 0, sizeof(prog_kinds));
	memset(assigned, 0, sizeof(assigned));
	next_number = PROGRAM_FIRST;
	header_mode = 0;
	last_image = true;
	image_rev = 1;
}

static void add_definition(const char *name, u16 number)
{
	if (defs_count == defs_max) {
		defs_max = defs_max ? 2 * defs_max : 256;
		defs = realloc(defs, defs_max * sizeof(*defs));
		if (defs == NULL) {
			printf("Out of memory.\n");
			exit(1);
		}
	}
	defs[defs_count].name = strdup(name);
	defs[defs_count].number = number;
	defs[defs_count].level = level;
	defs[defs_count].alive = true;
	defs_count++;
}

/*  The token toke finds for a name, or -1  */
static int find_name(const char *name)
{
	int indx;
	unsigned int number;

	for (indx = defs_count - 1; indx >= 0; indx--) {
		if (defs[indx].alive && defs[indx].level == level
		    && strcasecmp(defs[indx].name, name) == 0)
			return defs[indx].number;
	}
	for (number = 0; number < PROGRAM_FIRST; number++) {
		if (std_names[number] != NULL
		    && strcasecmp(std_names[number], name) == 0)
			return number;
	}
	return -1;
}

/*  The name under which toke finds a token, or NULL  */
static const char *name_of(u16 number)
{
	int indx;

	if (number >= FCODE_COUNT)
		return NULL;
	for (indx = defs_count - 1; indx >= 0; indx--) {
		if (defs[indx].number == number) {
			if (!defs[indx].alive || defs[indx].level != level)
				return NULL;
			if (find_name(defs[indx].name) != number)
				return NULL;
			return defs[indx].name;
		}
	}
	if (std_names[number] != NULL && find_name(std_names[number]) == number)
		return std_names[number];
	return NULL;
}

/*  fcode-end:  toke forgets the names defined so far, but goes on
 *      with the token numbers
 */
static void forget_names(void)
{
	int indx;

	for (indx = 0; indx < defs_count; indx++)
		defs[indx].alive = false;
	level = 0;
}

static void new_device(void)
{
	level++;
}

static void finish_device(void)
{
	int indx;

	for (indx = 0; indx < defs_count; indx++)
		if (defs[indx].level == level)
			defs[indx].alive = false;
	level--;
}

/*  The name for a headerless token:  unnamed-800, or unnamed-800-2
 *      and so on if that name was used before.
 */
static void unnamed_name(char *name, size_t size, u16 number)
{
	int count = 1;

	snprintf(name, size, "unnamed-%x", number);
	while (find_name(name) >= 0) {
		count++;
		snprintf(name, size, "unnamed-%x-%d", number, count);
	}
}

/*  Whether toke takes a name as it is, as the name of a definition,
 *      and finds it again.  A definition would hide the words of toke
 *      this output uses, and the words that read the text after them
 *      would read it differently.
 */
static bool usable_name(const u8 *name, unsigned int len)
{
	static const char *reserved[] = {
		/*  Words that read the text after them  */
		"(", ".(", "\"", ".\"", "s\"", "'", "[']", "to", "is",
		"h#", "d#", "o#", "b#", "a#", "al#", "char", "[char]", "ascii",
		"control", "fload", "encode-file", "tokenizer[", "f[", "alias",
		"[message]", "#message", "[#message]", "save-image", "save-img",
		"[flag]", "#flag", "[#flag]", "f[']", "abort\"", "{", "->",
		/*  Words this output uses  */
		"]tokenizer", "emit-byte", "emit-fcode", "next-fcode",
		"fcode-format", "fcode-checksum", "fcode-reset", "fcode-end", "start0", "start1", "start2",
		"start4", "version1", "headerless", "headers", "external",
		"instance", "recurse", "new-device", "finish-device",
		"pci-header", "pci-header-end", "pci-architecture",
		"pci-data-structure-start", "pci-data-structure-length",
		"pci-entry", "pci-revision", "set-vpd-offset", "rom-size",
		"last-image", "not-last-image",
		":", ";", "value", "variable", "constant", "create", "defer",
		"buffer:", "field",
		"if", "else", "then", "begin", "while", "repeat", "until",
		"again", "do", "?do", "loop", "+loop", "leave", "case", "of",
		"endof", "endcase",
		NULL
	};
	unsigned int indx;
	char buf[32];

	if (len == 0 || len > 31)
		return false;
	for (indx = 0; indx < len; indx++)
		if (!isgraph(name[indx]) || name[indx] == '\\')
			return false;
	memcpy(buf, name, len);
	buf[len] = 0;
	for (indx = 0; reserved[indx] != NULL; indx++)
		if (strcasecmp(buf, reserved[indx]) == 0)
			return false;
	return true;
}

/* **************************************************************************
 *
 *      Operations, decoded from one FCode block
 *
 **************************************************************************** */

enum op_kind { OP_TOKEN, OP_LIT, OP_STRING, OP_TICK, OP_TO, OP_BRANCH,
	OP_DEFINE, OP_BAD
};

struct op {
	enum op_kind kind;
	unsigned int pos;	/*  In the file  */
	unsigned int end;	/*  After the operands  */
	u16 fc;
	u32 lit;
	u16 tok;		/*  Operand of ' and to, or number defined  */
	unsigned int str;	/*  Position of a string or name  */
	unsigned int slen;
	unsigned int offpos;	/*  Position of the offset  */
	unsigned int offlen;
	int target;		/*  Of the branch  */
	bool neutral;		/*  A then that resolves a while  */
	const char *word;	/*  Control word, "" for none, NULL if raw  */
};

static struct op *ops;
static int ops_count, ops_max;

static struct op *new_op(void)
{
	if (ops_count == ops_max) {
		ops_max = ops_max ? 2 * ops_max : 1024;
		ops = realloc(ops, ops_max * sizeof(*ops));
		if (ops == NULL) {
			printf("Out of memory.\n");
			exit(1);
		}
	}
	memset(&ops[ops_count], 0, sizeof(ops[0]));
	return &ops[ops_count++];
}

/*  Read an FCode number at pos, or return false at the end  */
static bool read_fcode(unsigned int *pos, unsigned int end, u16 *fc)
{
	if (*pos >= end)
		return false;
	*fc = in[(*pos)++];
	if (*fc != 0 && *fc < 0x10) {
		if (*pos >= end)
			return false;
		*fc = (*fc << 8) | in[(*pos)++];
	}
	return true;
}

/*  Decode the body of an FCode block, from pos up to end.  An end0
 *      that ends it is not kept;  fcode-end writes it.  If stop_at_end0
 *      is true, stop at the first end0 instead of only at end.  Return
 *      the position after the last whole operation.
 */
static unsigned int decode_body(unsigned int pos, unsigned int end,
				bool offs16, bool stop_at_end0, bool *ended)
{
	*ended = false;
	ops_count = 0;
	while (pos < end) {
		struct op *op = new_op();
		unsigned int start = pos;
		u16 fc;

		op->pos = pos;
		if (!read_fcode(&pos, end, &fc)) {
			ops_count--;
			return start;
		}
		op->fc = fc;
		op->kind = OP_TOKEN;
		switch (fc) {
		case FC_END0:
			if (pos == end || stop_at_end0) {
				*ended = true;
				ops_count--;
				return pos;
			}
			break;
		case FC_LIT:
			if (pos + 4 > end)
				goto cut;
			op->kind = OP_LIT;
			op->lit = be32(pos);
			pos += 4;
			break;
		case FC_STRING:
			if (pos >= end || pos + 1 + in[pos] > end)
				goto cut;
			op->kind = OP_STRING;
			op->slen = in[pos];
			op->str = pos + 1;
			pos += 1 + op->slen;
			break;
		case FC_TICK:
		case FC_TO:
			op->kind = (fc == FC_TICK) ? OP_TICK : OP_TO;
			if (!read_fcode(&pos, end, &op->tok))
				goto cut;
			break;
		case FC_NEW_TOKEN:
		case FC_NAMED_TOKEN:
		case FC_EXT_TOKEN:
			op->kind = OP_DEFINE;
			if (fc != FC_NEW_TOKEN) {
				if (pos >= end || pos + 1 + in[pos] > end)
					goto cut;
				op->slen = in[pos];
				op->str = pos + 1;
				pos += 1 + op->slen;
			}
			if (!read_fcode(&pos, end, &op->tok))
				goto cut;
			break;
		case FC_OFFSET16:
			offs16 = true;
			break;
		default:
			if (is_branch(fc)) {
				op->kind = OP_BRANCH;
				op->offpos = pos;
				op->offlen = offs16 ? 2 : 1;
				if (pos + op->offlen > end)
					goto cut;
				if (offs16) {
					op->target = pos + (s16) be16(pos);
				} else {
					op->target = pos + (s8) in[pos];
				}
				pos += op->offlen;
			}
			break;
		}
		op->end = pos;
		continue;
 cut:
		ops_count--;
		return start;
	}
	return pos;
}

/* **************************************************************************
 *
 *      The control structures of a region:  ops[first] to ops[last-1]
 *
 **************************************************************************** */

enum cs_type { CS_ORIG, CS_DEST, CS_DO, CS_CASE, CS_OF };

struct cs_entry {
	enum cs_type type;
	int target;		/*  ORIG, OF:  where the branch goes;
				 *  DEST:  where a branch back goes  */
	int op;			/*  The op that made it  */
	int endofs;		/*  CASE:  first endof in its list  */
};

static bool analyze_region(int first, int last)
{
	struct cs_entry *stack;
	int depth = 0;
	int *endof_next;	/*  Chains the endofs of a case  */
	int indx;
	bool ok = true;

	stack = malloc((last - first + 1) * sizeof(*stack));
	endof_next = malloc((last - first + 1) * sizeof(*endof_next));
	if (stack == NULL || endof_next == NULL) {
		printf("Out of memory.\n");
		exit(1);
	}

	for (indx = first; indx < last && ok; indx++) {
		struct op *op = &ops[indx];
		struct op *next = (indx + 1 < last) ? &ops[indx + 1] : NULL;
		int after = op->offpos + op->offlen;
		struct cs_entry *top = depth ? &stack[depth - 1] : NULL;

		switch (op->fc) {
		case FC_QBRANCH:
		case FC_BBRANCH:
			if (op->target > (int) op->offpos) {
				if (op->fc == FC_QBRANCH) {
					op->word = "if";
					stack[depth].type = CS_ORIG;
					stack[depth].target = op->target;
					stack[depth].op = indx;
					depth++;
					break;
				}
				/*  else:  bbranch b(>resolve)  */
				if (next == NULL || next->fc != FC_RESOLVE
				    || top == NULL || top->type != CS_ORIG
				    || top->target != (int) next->end) {
					ok = false;
					break;
				}
				op->word = "else";
				next->word = "";
				top->target = op->target;
				top->op = indx;
				indx++;
				break;
			}
			/*  A branch back:  until  again  or  repeat .
			 *      The ORIGs above its DEST are those of  while .
			 */
			{
				int d = depth - 1, k, whiles;

				while (d >= 0 && stack[d].type == CS_ORIG)
					d--;
				whiles = depth - 1 - d;
				if (d < 0 || stack[d].type != CS_DEST
				    || stack[d].target != op->target) {
					ok = false;
					break;
				}
				for (k = d + 1; k < depth; k++) {
					if (ops[stack[k].op].fc != FC_QBRANCH) {
						ok = false;
						break;
					}
					ops[stack[k].op].word = "while";
				}
				if (!ok)
					break;
				for (k = d; k < depth - 1; k++)
					stack[k] = stack[k + 1];
				depth--;
				top = depth ? &stack[depth - 1] : NULL;
				if (op->fc == FC_QBRANCH) {
					op->word = "until";
				} else if (whiles > 0 && next != NULL
					   && next->fc == FC_RESOLVE
					   && top->target == (int) next->end) {
					op->word = "repeat";
					next->word = "";
					depth--;
					indx++;
				} else {
					op->word = "again";
				}
			}
			break;
		case FC_RESOLVE:
			if (top == NULL || top->type != CS_ORIG
			    || top->target != (int) op->end) {
				ok = false;
				break;
			}
			op->word = "then";
			/*  After  begin ... while ... while ... repeat  */
			op->neutral = ops[top->op].word != NULL
			    && strcmp(ops[top->op].word, "while") == 0;
			depth--;
			break;
		case FC_MARK:
			op->word = "begin";
			stack[depth].type = CS_DEST;
			stack[depth].target = op->end;
			stack[depth].op = indx;
			depth++;
			break;
		case FC_DO:
		case FC_QDO:
			op->word = (op->fc == FC_DO) ? "do" : "?do";
			stack[depth].type = CS_DO;
			stack[depth].target = op->target;
			stack[depth].op = indx;
			depth++;
			break;
		case FC_LOOP:
		case FC_PLOOP:
			if (top == NULL || top->type != CS_DO
			    || top->target != after
			    || op->target != (int) (ops[top->op].offpos
						    + ops[top->op].offlen)) {
				ok = false;
				break;
			}
			op->word = (op->fc == FC_LOOP) ? "loop" : "+loop";
			depth--;
			break;
		case FC_LEAVE:
			{
				int d;
				for (d = depth - 1; d >= 0; d--)
					if (stack[d].type == CS_DO)
						break;
				if (d < 0) {
					ok = false;
					break;
				}
				op->word = "leave";
			}
			break;
		case FC_CASE:
			op->word = "case";
			stack[depth].type = CS_CASE;
			stack[depth].op = indx;
			stack[depth].endofs = -1;
			depth++;
			break;
		case FC_OF:
			if (top == NULL || top->type != CS_CASE) {
				ok = false;
				break;
			}
			op->word = "of";
			stack[depth].type = CS_OF;
			stack[depth].target = op->target;
			stack[depth].op = indx;
			depth++;
			break;
		case FC_ENDOF:
			if (top == NULL || top->type != CS_OF
			    || top->target != after) {
				ok = false;
				break;
			}
			op->word = "endof";
			depth--;
			top = &stack[depth - 1];
			endof_next[indx - first] = top->endofs;
			top->endofs = indx;
			break;
		case FC_ENDCASE:
			if (top == NULL || top->type != CS_CASE) {
				ok = false;
				break;
			}
			{
				int e;
				for (e = top->endofs; e >= 0;
				     e = endof_next[e - first]) {
					if (ops[e].target != (int) op->end)
						ok = false;
				}
			}
			op->word = "endcase";
			depth--;
			break;
		}
	}
	if (depth != 0)
		ok = false;

	if (!ok) {
		for (indx = first; indx < last; indx++)
			if (is_control(ops[indx].fc))
				ops[indx].word = NULL;
	}
	free(stack);
	free(endof_next);
	return ok;
}

/* **************************************************************************
 *
 *      Printing the operations
 *
 **************************************************************************** */

static int colon_token;		/*  Token being defined by : or -1  */
static int do_depth;		/*  Of the do loops printed as such  */
static bool *paired;		/*  new-device and finish-device that match  */
static char colon_name[300];	/*  Its name  */

/*  Two words that must be on the same line  */
static void out_pair(const char *first, const char *second)
{
	char *both = malloc(strlen(first) + strlen(second) + 2);

	if (both == NULL) {
		printf("Out of memory.\n");
		exit(1);
	}
	snprintf(both, strlen(first) + strlen(second) + 2, "%s %s", first,
		 second);
	out_word(both);
	free(both);
}

static void out_number(u32 value)
{
	char word[16];

	snprintf(word, sizeof(word), "%x", value);
	out_pair("h#", word);
}

/*  A string, in the syntax of  "  */
static void out_string(unsigned int pos, unsigned int len)
{
	char *text = malloc(6 * len + 8);
	char *p = text;
	bool in_hex = false;
	unsigned int indx;

	if (text == NULL) {
		printf("Out of memory.\n");
		exit(1);
	}
	*p++ = '"';
	*p++ = ' ';
	for (indx = 0; indx < len; indx++) {
		u8 c = in[pos + indx];
		if (isprint(c) && c != '\\') {
			if (in_hex) {
				*p++ = ')';
				in_hex = false;
			}
			*p++ = c;
			if (c == '"')
				*p++ = '"';
		} else {
			if (!in_hex) {
				*p++ = '"';
				*p++ = '(';
				in_hex = true;
			} else {
				*p++ = ' ';
			}
			p += snprintf(p, 3, "%02x", c);
		}
	}
	if (in_hex)
		*p++ = ')';
	*p++ = '"';
	*p = 0;
	/*  Keep the string on one line, as toke reads it  */
	if (column > 0 && column + 1 + (int) strlen(text) > LINE_WIDTH)
		out_newline();
	out_word(text);
	free(text);
}

/*  A reference to a token:  by name, or else by  emit-fcode  */
static void out_token(u16 number)
{
	const char *name = name_of(number);

	if (name != NULL)
		out_word(name);
	else
		out_emit_fcode(number);
}

/*  The bytes of an op after its FCode, written by  emit-byte  */
static void out_operands(struct op *op)
{
	unsigned int after_fc = op->pos + ((op->fc < 0x100) ? 1 : 2);
	out_bytes(after_fc, op->end - after_fc);
}

/*  An op printed as its FCode and the bytes after it  */
static void out_raw(struct op *op)
{
	if (std_names[op->fc] != NULL && name_of(op->fc) != NULL
	    && op->fc != FC_END0 && op->fc != FC_END1 && !is_starter(op->fc)
	    && op->fc != FC_NEW_DEVICE && op->fc != FC_FINISH_DEV)
		out_word(std_names[op->fc]);
	else
		out_emit_fcode(op->fc);
	out_operands(op);
}

static void out_control(struct op *op)
{
	static const char *opens[] = { "if", "begin", "do", "?do", "case",
		"of", NULL };
	static const char *middles[] = { "else", "while", NULL };
	const char *word = op->word;
	int i;
	bool open = false, middle = false;

	for (i = 0; opens[i]; i++)
		if (strcmp(word, opens[i]) == 0)
			open = true;
	for (i = 0; middles[i]; i++)
		if (strcmp(word, middles[i]) == 0)
			middle = true;

	out_newline();
	if ((middle || !open) && !op->neutral && strcmp(word, "leave") != 0
	    && indent > 0)
		indent--;
	out_word(word);
	out_newline();
	if (open || middle)
		indent++;
}

static void out_header_mode(int mode)
{
	static const char *modes[] = { "headerless", "headers", "external" };

	if (mode != header_mode) {
		out_line(modes[mode]);
		header_mode = mode;
	}
}

/*  Set the number toke assigns next  */
static void out_next_number(u16 number)
{
	char word[8];

	if (assigned[number]) {
		out_line("fcode-reset");
		memset(assigned, 0, sizeof(assigned));
		next_number = PROGRAM_FIRST;
	}
	if (number != next_number) {
		out_newline();
		out_word("tokenizer[");
		snprintf(word, sizeof(word), "%x", number);
		out_word(word);
		out_word("next-fcode");
		out_word("]tokenizer");
		out_newline();
	}
	assigned[number] = true;
	next_number = number + 1;
}

static int colon_end(int colon);
static int prepared = -1;	/*  Definition whose number is set  */

/*  Before the definition at ops[indx]:  set the header mode and the
 *      number toke assigns.
 */
static void prepare_definition(int indx)
{
	struct op *op = &ops[indx];

	out_newline();
	if (ops[indx + 1].fc == FC_COLON)
		out_newline();
	out_header_mode(op->fc == FC_NEW_TOKEN ? 0
			: op->fc == FC_NAMED_TOKEN ? 1 : 2);
	out_next_number(op->tok);
	prepared = indx;
}

/*  Whether ops[indx] pushes one number  */
static bool is_number(int indx)
{
	return ops[indx].kind == OP_LIT
	    || (ops[indx].kind == OP_TOKEN && ops[indx].fc >= 0xa4
		&& ops[indx].fc <= 0xa8 && name_of(ops[indx].fc) != NULL);
}

/*  Whether the definition at ops[indx] is printed with its definer  */
static bool by_name(int indx)
{
	struct op *op = &ops[indx];
	struct op *def = (indx + 1 < ops_count) ? &ops[indx + 1] : NULL;

	return op->kind == OP_DEFINE && def != NULL && is_definer(def->fc)
	    && def->kind == OP_TOKEN
	    && op->tok < FCODE_COUNT && op->tok >= PROGRAM_FIRST
	    && !(def->fc == FC_COLON && colon_end(indx + 1) < 0)
	    && !(op->fc != FC_NEW_TOKEN
		 && !usable_name(&in[op->str], op->slen));
}

/*  A definition:  ops[indx] defines a token, ops[indx+1] says how.
 *      Return the index of the last op printed.
 */
static int out_definition(int indx, int last)
{
	struct op *op = &ops[indx];
	struct op *def = (indx + 1 < last) ? &ops[indx + 1] : NULL;
	char name[300];
	bool named = (op->fc != FC_NEW_TOKEN);
	enum prog_kind kind;

	if (named) {
		memcpy(name, &in[op->str], op->slen);
		name[op->slen] = 0;
	} else {
		unnamed_name(name, sizeof(name), op->tok);
	}

	if (!by_name(indx)) {
		/*  Write the definition byte by byte  */
		out_raw(op);
		if (op->tok < FCODE_COUNT) {
			prog_kinds[op->tok] = PK_NONE;
		}
		return indx;
	}

	if (prepared != indx)
		prepare_definition(indx);
	prepared = -1;
	out_pair(definer_word(def->fc), name);
	if (verbose) {
		char comment[16];

		snprintf(comment, sizeof(comment), "( 0x%03x )", op->tok);
		out_word(comment);
	}

	switch (def->fc) {
	case FC_COLON:
		kind = PK_COLON;
		break;
	case FC_VALUE:
		kind = PK_VALUE;
		break;
	case FC_DEFER:
		kind = PK_DEFER;
		break;
	default:
		kind = PK_OTHER;
	}
	prog_kinds[op->tok] = kind;

	if (def->fc == FC_COLON) {
		/*  toke finds the name only after  ;  */
		colon_token = op->tok;
		strcpy(colon_name, name);
		out_newline();
		indent++;
	} else {
		add_definition(name, op->tok);
		out_newline();
	}
	return indx + 1;
}

static void end_colon(void)
{
	if (indent > 0)
		indent--;
	out_line(";");
	/*  Now toke finds the name  */
	if (colon_token >= 0)
		add_definition(colon_name, colon_token);
	colon_token = -1;
}

/*  toke allows  instance  only before value, variable, defer or buffer:  */
static bool instance_ok(int indx, bool in_colon)
{
	u16 fc;

	if (in_colon || indx + 2 >= ops_count || !by_name(indx + 1))
		return false;
	fc = ops[indx + 2].fc;
	return fc == FC_VALUE || fc == FC_VARIABLE || fc == FC_DEFER
	    || fc == FC_BUFFER;
}

static void out_op(struct op *op, bool in_colon)
{
	switch (op->kind) {
	case OP_LIT:
		out_number(op->lit);
		return;
	case OP_STRING:
		out_string(op->str, op->slen);
		return;
	case OP_TICK:
		if (name_of(op->tok) != NULL) {
			out_pair("[']", name_of(op->tok));
		} else {
			out_raw(op);
		}
		return;
	case OP_TO:
		{
			bool ok = name_of(op->tok) != NULL;
			if (ok && op->tok >= PROGRAM_FIRST)
				ok = prog_kinds[op->tok] == PK_VALUE
				    || prog_kinds[op->tok] == PK_DEFER;
			else if (ok)
				ok = std_kinds[op->tok] == STD_VALUE
				    || std_kinds[op->tok] == STD_DEFER;
			if (ok) {
				out_pair(fcode_v2 ? "is" : "to", name_of(op->tok));
			} else {
				out_raw(op);
			}
		}
		return;
	case OP_BRANCH:
	case OP_TOKEN:
		if (op->word != NULL) {
			if (op->word[0] != 0)
				out_control(op);
			if (op->fc == FC_DO || op->fc == FC_QDO)
				do_depth++;
			if (op->fc == FC_LOOP || op->fc == FC_PLOOP)
				do_depth--;
			return;
		}
		if (is_control(op->fc)) {
			out_raw(op);
			return;
		}
		break;
	default:
		out_raw(op);
		return;
	}

	/*  A plain token  */
	if (in_colon && op->fc == colon_token) {
		out_word("recurse");
		return;
	}
	/*  toke allows these only where it sees a do loop  */
	if (((op->fc == FC_I || op->fc == FC_UNLOOP) && do_depth < 1)
	    || (op->fc == FC_J && do_depth < 2)
	    || (op->fc == FC_EXIT && !in_colon)
	    || (op->fc == FC_INSTANCE && !instance_ok(op - ops, in_colon))) {
		out_emit_fcode(op->fc);
		return;
	}
	if (op->fc == FC_INSTANCE) {
		/*  On the line of the definition it applies to  */
		prepare_definition(op - ops + 1);
		out_word("instance");
		return;
	}
	if (!in_colon && op->fc == FC_NEW_DEVICE && paired[op - ops]
	    && name_of(op->fc)) {
		out_line("new-device");
		new_device();
		indent++;
		return;
	}
	if (!in_colon && op->fc == FC_FINISH_DEV && paired[op - ops]
	    && level > 0 && name_of(op->fc)) {
		if (indent > 0)
			indent--;
		out_line("finish-device");
		finish_device();
		return;
	}
	if (op->fc == FC_NEW_DEVICE || op->fc == FC_FINISH_DEV
	    || op->fc == FC_SEMICOLON || is_starter(op->fc)
	    || is_definer(op->fc) || op->fc == FC_END0 || op->fc == FC_END1) {
		out_emit_fcode(op->fc);
		return;
	}
	out_token(op->fc);
}

/*  Print ops[0] .. ops[ops_count-1], the body of an FCode block  */
static void pair_devices(void)
{
	int *stack = malloc((ops_count + 1) * sizeof(int));
	int depth = 0, indx;
	bool in_colon = false;

	free(paired);
	paired = calloc(ops_count + 1, sizeof(bool));
	if (stack == NULL || paired == NULL) {
		printf("Out of memory.\n");
		exit(1);
	}
	for (indx = 0; indx < ops_count; indx++) {
		if (ops[indx].fc == FC_COLON)
			in_colon = true;
		else if (ops[indx].fc == FC_SEMICOLON)
			in_colon = false;
		else if (in_colon || ops[indx].kind != OP_TOKEN)
			continue;
		else if (ops[indx].fc == FC_NEW_DEVICE)
			stack[depth++] = indx;
		else if (ops[indx].fc == FC_FINISH_DEV && depth > 0) {
			paired[stack[--depth]] = true;
			paired[indx] = true;
		}
	}
	free(stack);
}

/*  The index of the  b(;)  that ends the colon definition whose
 *      b(:)  is ops[colon], or -1
 */
static int colon_end(int colon)
{
	int end = colon + 1;

	while (end < ops_count && ops[end].fc != FC_SEMICOLON
	       && ops[end].kind != OP_DEFINE)
		end++;
	if (end < ops_count && ops[end].fc == FC_SEMICOLON
	    && ops[end].kind == OP_TOKEN)
		return end;
	return -1;
}

static bool is_colon_by_name(int indx)
{
	return ops[indx].kind == OP_DEFINE && by_name(indx)
	    && ops[indx + 1].fc == FC_COLON;
}

static void out_body(void)
{
	int indx = 0;

	colon_token = -1;
	do_depth = 0;
	pair_devices();
	while (indx < ops_count) {
		int end, i;

		if (is_colon_by_name(indx)) {
			/*  A colon definition, up to its  b(;)  */
			int first = indx + 2;

			end = colon_end(indx + 1);
			out_definition(indx, ops_count);
			analyze_region(first, end);
			do_depth = 0;
			for (i = first; i < end; i++)
				out_op(&ops[i], true);
			end_colon();
			indx = end + 1;
			continue;
		}

		if (ops[indx].kind == OP_DEFINE) {
			indx = out_definition(indx, ops_count) + 1;
			continue;
		}

		/*  Code between definitions.  toke allows no definition
		 *      inside a control structure.
		 */
		end = indx;
		while (end < ops_count && ops[end].kind != OP_DEFINE)
			end++;
		analyze_region(indx, end);
		for (i = indx; i < end; i++) {
			/*  The value of a definition goes on its line  */
			if (i == end - 1 && end + 1 < ops_count && is_number(i)
			    && by_name(end)
			    && (ops[end + 1].fc == FC_VALUE
				|| ops[end + 1].fc == FC_CONSTANT
				|| ops[end + 1].fc == FC_BUFFER
				|| ops[end + 1].fc == FC_FIELD))
				prepare_definition(end);
			out_op(&ops[i], false);
		}
		indx = end;
	}
	out_newline();
}

/* **************************************************************************
 *
 *      FCode blocks and PCI images
 *
 **************************************************************************** */

/*  Decode the FCode block at pos, which ends no later than limit,
 *      and set *end to the position after it.  Return why toke cannot
 *      write its header, or NULL.  With ignore_length, a block whose
 *      header length does not match is decoded up to its end0 instead.
 */
static const char *decode_block(unsigned int pos, unsigned int limit,
				unsigned int *end, bool *sun, int *checksum,
				bool *len_ignored)
{
	u16 starter = in[pos];
	u32 len, sum = 0;
	unsigned int body_end, indx;
	bool ended;

	*len_ignored = false;
	if (pos + 8 > limit) {
		*end = limit;
		return "The FCode header is cut short";
	}
	len = be32(pos + 4);
	*end = (len >= 8 && len <= limit - pos) ? pos + len : limit;
	if (in[pos + 1] > 8)
		return "The format byte is reserved";

	body_end = decode_body(pos + 8, *end, starter != FC_VERSION1, false,
			       &ended);
	if (*end != pos + len || !ended || body_end != *end) {
		if (!ignore_length) {
			if (*end != pos + len)
				return "The FCode length is wrong";
			return "The FCode does not end with end0";
		}
		body_end = decode_body(pos + 8, limit, starter != FC_VERSION1,
				       true, &ended);
		if (!ended) {
			*end = limit;
			return "The FCode does not end with end0";
		}
		*end = body_end;
		*len_ignored = true;
		*sun = false;
		*checksum = -1;
		return NULL;
	}

	for (indx = pos + 8; indx < *end; indx++)
		sum += in[indx];
	/*  A checksum that is neither the IEEE nor the Sun sum is kept
	 *      with  fcode-checksum
	 */
	*sun = (u16)sum != be16(pos + 2);
	*checksum = -1;
	if (*sun && sun_checksum(sum) != be16(pos + 2)) {
		*sun = false;
		*checksum = be16(pos + 2);
	}
	return NULL;
}

/*  Print the FCode block at pos, which ends no later than limit, after
 *      pci-entry  if entry is true.  Return the position after it.
 */
static unsigned int out_fcode_block(unsigned int pos, unsigned int limit,
				    bool entry, bool *any_len_ignored)
{
	unsigned int end;
	bool sun, len_ignored;
	int checksum;
	const char *why = decode_block(pos, limit, &end, &sun, &checksum,
				       &len_ignored);

	if (entry) {
		out_newline();
		out_line("tokenizer[ pci-entry ]tokenizer");
	}

	/*  toke writes the header from what follows it, so a header that
	 *      does not match what follows is written byte by byte.
	 */
	if (why != NULL) {
		char text[100];

		snprintf(text, sizeof(text), "%s;  the FCode block "
			 "follows byte by byte.", why);
		out_remark(text);
		out_bytes(pos, end - pos);
		out_newline();
		return end;
	}

	if (len_ignored) {
		char text[128];

		if (any_len_ignored != NULL)
			*any_len_ignored = true;
		snprintf(text, sizeof(text),
			 "The FCode length (%u) was ignored (actual %u);  "
			 "toke will write the actual length and checksum.",
			 be32(pos + 4), end - pos);
		out_remark(text);
	}

	out_newline();
	if (sun)
		out_line("[flag] Sun-Style-Checksum");
	out_line(starter_name(in[pos]));
	if (in[pos + 1] != 8) {
		char text[48];

		snprintf(text, sizeof(text), "tokenizer[ %x fcode-format ]tokenizer",
			 in[pos + 1]);
		out_line(text);
	}
	if (checksum >= 0) {
		char text[48];

		out_remark("The checksum is wrong;  fcode-checksum keeps it.");
		snprintf(text, sizeof(text),
			 "tokenizer[ %x fcode-checksum ]tokenizer", checksum);
		out_line(text);
	}
	indent = 0;
	out_body();
	indent = 0;
	out_line("fcode-end");
	forget_names();
	if (sun)
		out_line("[flag] noSun-Style-Checksum");
	return end;
}

/*  Whether pos starts a PCI ROM header with a PCI Data Structure  */
static bool is_rom_header(unsigned int pos)
{
	unsigned int ds;

	if (pos + sizeof(rom_header_t) > in_len)
		return false;
	if (in[pos] != 0x55 || in[pos + 1] != 0xaa)
		return false;
	ds = le16(pos + 0x18);
	if (pos + ds + sizeof(pci_data_t) > in_len)
		return false;
	return memcmp(&in[pos + ds], "PCIR", 4) == 0;
}

static bool all_zero(unsigned int pos, unsigned int len)
{
	unsigned int indx;
	for (indx = 0; indx < len; indx++)
		if (in[pos + indx] != 0)
			return false;
	return true;
}

/*  Print the PCI image at pos;  return the position after it  */
static unsigned int out_pci_image(unsigned int pos)
{
	unsigned int ds = le16(pos + 0x18);
	unsigned int p = pos + ds;	/*  PCI Data Structure  */
	unsigned int dlen = le16(p + 0x0a);
	unsigned int ilen = le16(p + 0x10) * 512;
	unsigned int image_end = pos + ilen;
	unsigned int fcode = pos + le16(pos + 2);
	unsigned int ds_end = p + dlen;
	unsigned int at;
	int arch = -1;		/*  For pci-architecture  */
	bool entry = false;	/*  For pci-entry  */
	bool sun, len_ignored, any_len_ignored = false;
	int checksum;
	bool bad_pci_len = (ilen == 0 || image_end > in_len);
	bool directives;
	char word[16];

	if (bad_pci_len)
		image_end = in_len;

	/*  An image that is not Open Firmware, written as it is  */
	if (in[p + 0x14] != 1) {
		out_remark("A PCI image that is not Open Firmware:");
		out_bytes(pos, image_end - pos);
		out_newline();
		return image_end;
	}

	/*  Offset 2 that does not point to FCode, as pci-architecture
	 *      writes it, with the FCode right after the PCI Data Structure
	 */
	if ((fcode < ds_end || fcode + 8 > image_end || !is_starter(in[fcode]))
	    && ds_end + 8 <= image_end && is_starter(in[ds_end])) {
		arch = le16(pos + 2);
		fcode = ds_end;
	}

	/*  With -i, if the FCode block does not fit inside image_end
	 *      (and no next PCI image starts there), extend to in_len.
	 */
	if (ignore_length && !bad_pci_len && image_end < in_len
	    && !is_rom_header(image_end)
	    && fcode >= ds_end && fcode + 8 <= in_len
	    && is_starter(in[fcode])
	    && decode_block(fcode, image_end, &at, &sun, &checksum,
			    &len_ignored) != NULL
	    && decode_block(fcode, in_len, &at, &sun, &checksum,
			    &len_ignored) == NULL) {
		bad_pci_len = true;
		image_end = in_len;
	}

	directives = ds >= offsetof(rom_header_t, padd)
	    && dlen >= sizeof(pci_data_t)
	    && (!bad_pci_len || ignore_length)
	    && ds_end <= fcode && fcode + 8 <= image_end
	    && is_starter(in[fcode])
	    && all_zero(pos + 4, 0x14)
	    && all_zero(pos + offsetof(rom_header_t, padd),
			ds - offsetof(rom_header_t, padd))
	    && all_zero(p + sizeof(pci_data_t), dlen - sizeof(pci_data_t))
	    && in[p + 0x0c] == 0 && (in[p + 0x15] & 0x7f) == 0
	    && le16(p + 0x16) == 0;

	if (!directives) {
		/*  The header byte by byte, then what follows  */
		fcode = pos + le16(pos + 2);
		if (fcode < ds_end || fcode + 8 > image_end
		    || !is_starter(in[fcode]))
			fcode = ds_end;
		if (fcode > image_end)
			fcode = image_end;
		out_bytes(pos, fcode - pos);
		out_newline();
	} else {
		if (bad_pci_len) {
			char text[128];

			snprintf(text, sizeof(text),
				 "The PCI image length (%u) was ignored "
				 "(file has %u);  toke will write the actual "
				 "length.", ilen, image_end - pos);
			out_remark(text);
		}
		out_newline();
		out_word("tokenizer[");
		if (ds != sizeof(rom_header_t)) {
			snprintf(word, sizeof(word), "%x", ds);
			out_word(word);
			out_word("pci-data-structure-start");
		}
		if (dlen != sizeof(pci_data_t)) {
			snprintf(word, sizeof(word), "%x", dlen);
			out_word(word);
			out_word("pci-data-structure-length");
		}
		if (le16(p + 8) != 0) {
			snprintf(word, sizeof(word), "%x", le16(p + 8));
			out_word(word);
			out_word("set-vpd-offset");
		}
		if (le16(p + 0x12) != image_rev) {
			image_rev = le16(p + 0x12);
			snprintf(word, sizeof(word), "%x", image_rev);
			out_word(word);
			out_word("pci-revision");
		}
		if (arch >= 0) {
			snprintf(word, sizeof(word), "%x", arch);
			out_word(word);
			out_word("pci-architecture");
		}
		snprintf(word, sizeof(word), "%x", le16(p + 4));
		out_word(word);
		snprintf(word, sizeof(word), "%x", le16(p + 6));
		out_word(word);
		snprintf(word, sizeof(word), "%x",
			 in[p + 0x0d] | (in[p + 0x0e] << 8)
			 | (in[p + 0x0f] << 16));
		out_word(word);
		out_word("pci-header");
		out_word("]tokenizer");
		out_newline();
		if (((in[p + 0x15] & 0x80) != 0) != last_image) {
			last_image = !last_image;
			out_line(last_image ? "last-image" : "not-last-image");
		}
		/*  FCode blocks before the one offset 2 points to, then
		 *      pci-entry;  or the bytes before it.
		 */
		at = ds_end;
		while (at < fcode) {
			u32 blen = (at + 8 <= fcode) ? be32(at + 4) : 0;
			if (is_starter(in[at]) && blen >= 8
			    && blen <= fcode - at) {
				at = out_fcode_block(at, at + blen, false,
						     &any_len_ignored);
				entry = true;
			} else {
				out_bytes(at, fcode - at);
				out_newline();
				at = fcode;
			}
		}
		/*  toke points offset 2 to the first FCode header it
		 *      writes, so pci-entry  is needed if that is not the
		 *      one offset 2 points to.
		 */
		if (arch < 0
		    && decode_block(fcode, image_end, &at, &sun, &checksum,
				    &len_ignored) != NULL)
			entry = true;
	}

	/*  The FCode blocks in the image  */
	at = fcode;
	while (at + 8 <= image_end && is_starter(in[at])) {
		at = out_fcode_block(at, image_end, entry, &any_len_ignored);
		entry = false;
	}

	if (!directives) {
		out_bytes(at, image_end - at);
		out_newline();
		return image_end;
	}

	/*  The filler:  toke pads with zeros to the next 512 bytes  */
	{
		unsigned int keep = at;
		unsigned int indx;

		for (indx = at; indx < image_end; indx++)
			if (in[indx] != 0)
				keep = indx + 1;
		if (!bad_pci_len && !any_len_ignored && image_end - keep >= 512)
			keep = image_end - 511;
		if (keep < at)
			keep = at;
		out_bytes(at, keep - at);
		out_newline();
		out_line("pci-header-end");
	}
	/*  pci-header-end resets the numbers toke assigns  */
	memset(assigned, 0, sizeof(assigned));
	next_number = PROGRAM_FIRST;
	return image_end;
}

void forth_detokenize(void)
{
	unsigned int pos = 0;

	init_std_fcodes();
	in = indata;
	in_len = stream_max;
	column = 0;
	indent = 0;
	reset_definitions();

	if (ignore_length)
		printf("\\  Forth source from detok -s -i\n");
	else
		printf("\\  Forth source from detok -s;  toke turns it back into"
		       " the same bytes\n");

	while (pos < in_len) {
		if (is_rom_header(pos)) {
			pos = out_pci_image(pos);
		} else if (pos + 8 <= in_len && is_starter(in[pos])) {
			pos = out_fcode_block(pos, in_len, false, NULL);
		} else {
			unsigned int indx;
			bool all_ff = pos > 0;
			char word[16];

			for (indx = pos; indx < in_len; indx++)
				if (in[indx] != 0xff)
					all_ff = false;
			out_newline();
			if (all_ff) {
				out_word("tokenizer[");
				snprintf(word, sizeof(word), "%x", in_len);
				out_word(word);
				out_word("rom-size");
				out_word("]tokenizer");
			} else {
				out_bytes(pos, in_len - pos);
			}
			out_newline();
			pos = in_len;
		}
	}
	out_newline();
}
