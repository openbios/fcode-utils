/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  ppcdis.c - disassemble PowerPC instructions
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
 *      The 32-bit PowerPC instructions:  integer, floating point,
 *          branch, cache and supervisor, as in "PowerPC Microprocessor
 *          Family:  The Programming Environments for 32-Bit
 *          Microprocessors".  They are written in the syntax of the
 *          GNU assembler, with its simplified mnemonics for the common
 *          cases, such as  li  mr  blr  bne  slwi  mtctr .
 *
 *      A branch shows its target relative to the instruction, as
 *          .+0x10  or  .-8 ;  the code that Open Firmware compiles
 *          runs wherever it is put.  An absolute branch shows the
 *          address it goes to, sign-extended as the processor does.
 *
 *      Anything else, AltiVec among it, is written as  .long .
 *
 **************************************************************************** */

#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>

#include "ppcdis.h"

/*  The fields of an instruction  */
#define OP(i)	 ((i) >> 26)
#define RD(i)	 (((i) >> 21) & 31)
#define RA(i)	 (((i) >> 16) & 31)
#define RB(i)	 (((i) >> 11) & 31)
#define RC(i)	 (((i) >> 6) & 31)
#define MB(i)	 (((i) >> 6) & 31)
#define ME(i)	 (((i) >> 1) & 31)
#define XO(i)	 (((i) >> 1) & 0x3ff)
#define SIMM(i)	 ((int) (s16) ((i) & 0xffff))
#define UIMM(i)	 ((i) & 0xffff)
#define RCBIT(i) ((i) & 1)
#define OEBIT(i) (((i) >> 10) & 1)
#define CRFD(i)	 (((i) >> 23) & 7)
#define CRFS(i)	 (((i) >> 18) & 7)

static char *out;
static size_t room;

static void put(const char *format, ...)
{
	va_list args;
	int len;

	va_start(args, format);
	len = vsnprintf(out, room, format, args);
	va_end(args);
	if (len < 0)
		return;
	if ((size_t) len >= room)
		len = room ? room - 1 : 0;
	out += len;
	room -= len;
}

/*  A mnemonic, with  .  if the Rc bit is set  */
static void mnem(const char *name, u32 insn)
{
	put("%s%s ", name, RCBIT(insn) ? "." : "");
}

/*  A register that is 0 when it is r0, as in  0(0)  or  0,r3  */
static void reg_or_0(int reg)
{
	if (reg == 0)
		put("0");
	else
		put("r%d", reg);
}

static void target(s32 offset)
{
	if (offset < 0)
		put(".-0x%x", (unsigned int) -offset);
	else
		put(".+0x%x", (unsigned int) offset);
}

/*  Condition register field, written only if it is not cr0  */
static void crf_comma(int crf)
{
	if (crf != 0)
		put("cr%d,", crf);
}

static const char *cond_names[] = { "lt", "gt", "eq", "so" };
static const char *not_cond_names[] = { "ge", "le", "ne", "ns" };

static void cr_bit(int bit)
{
	if (bit < 4)
		put("%s", cond_names[bit]);
	else
		put("4*cr%d+%s", bit / 4, cond_names[bit % 4]);
}

static void dot_long(u32 insn)
{
	put(".long 0x%08x", insn);
}

/*  Whether bits that must be 0 are not;  then the word is a  .long  */
static bool reserved(u32 insn, u32 mask)
{
	if ((insn & mask) == 0)
		return false;
	dot_long(insn);
	return true;
}

/* **************************************************************************
 *
 *      Branches
 *
 **************************************************************************** */

enum bc_kind { BC_REL, BC_LR, BC_CTR };

static void branch_cond(u32 insn, enum bc_kind kind)
{
	int bo = RD(insn), bi = RA(insn);
	bool lk = RCBIT(insn), aa = (insn >> 1) & 1;
	s32 disp = (s32) ((insn & 0xfffc) ^ 0x8000) - 0x8000; /*  Sign-extended  */
	const char *to = kind == BC_LR ? "lr" : kind == BC_CTR ? "ctr" : "";
	const char *hint = "";
	char suffix[8];
	bool odd;

	if ((kind == BC_CTR && !(bo & 4)) || (kind != BC_REL && (insn & 0x0000f800))) {
		/*  bcctr that decrements the CTR is invalid  */
		dot_long(insn);
		return;
	}
	snprintf(suffix, sizeof(suffix), "%s%s%s", to, lk ? "l" : "",
		 (kind == BC_REL && aa) ? "a" : "");
	if (bo & 1)
		hint = (kind == BC_REL && disp < 0) ? "-" : "+";

	/*  The bits the processor ignores must be 0 for the simplified
	 *      mnemonics:  the z bits, and BI where no bit is tested.
	 *      Otherwise, and for a hint where CTR and a bit are tested,
	 *      the fields are written as they are, as for a branch always.
	 */
	odd = ((bo & 0x14) == 0x14 && (bo != 20 || bi != 0)) ||
	      ((bo & 0x14) == 0x04 && (bo & 0x02)) ||
	      ((bo & 0x14) == 0x10 && ((bo & 0x08) || bi != 0)) || ((bo & 0x14) == 0 && (bo & 1));

	if (odd || (bo & 0x14) == 0x14) {
		if (kind == BC_REL) {
			put("bc%s%s %d,%d,", lk ? "l" : "", aa ? "a" : "", bo, bi);
			if (aa)
				put("0x%x", (u32) disp);
			else
				target(disp);
		} else if (!odd) {
			put("b%s", suffix);
		} else {
			put("bc%s%s %d,%d", to, lk ? "l" : "", bo, bi);
		}
		return;
	}

	if ((bo & 0x14) == 0x04) {
		/*  On a bit of the condition register  */
		put("b%s%s%s ", (bo & 8) ? cond_names[bi % 4] : not_cond_names[bi % 4], suffix,
		    hint);
		if (kind == BC_REL) {
			crf_comma(bi / 4);
		} else if (bi / 4 != 0) {
			put("cr%d", bi / 4);
		}
	} else if ((bo & 0x14) == 0x10) {
		/*  On the CTR  */
		put("bd%sz%s%s ", (bo & 2) ? "" : "n", suffix, hint);
	} else {
		/*  On both  */
		put("bd%sz%s%s ", (bo & 2) ? "" : "n", (bo & 8) ? "t" : "f", suffix);
		cr_bit(bi);
		if (kind == BC_REL)
			put(",");
	}
	if (kind == BC_REL) {
		if (aa)
			put("0x%x", (u32) disp);
		else
			target(disp);
	}
	/*  Drop a blank after the mnemonic of  blr  and the like  */
	if (out[-1] == ' ') {
		out--;
		room++;
		*out = 0;
	}
}

static void branch(u32 insn)
{
	s32 disp = insn & 0x03fffffc;
	bool lk = RCBIT(insn), aa = (insn >> 1) & 1;

	if (disp & 0x02000000)
		disp -= 0x04000000;
	put("b%s%s ", lk ? "l" : "", aa ? "a" : "");
	if (aa)
		put("0x%x", (u32) disp);
	else
		target(disp);
}

/* **************************************************************************
 *
 *      Opcode 19:  branches to LR and CTR, condition register, rfi
 *
 **************************************************************************** */

static void op19(u32 insn)
{
	int d = RD(insn), a = RA(insn), b = RB(insn);
	const char *name = NULL;

	switch (XO(insn)) {
	case 0:
		if (!reserved(insn, 0x0063f801))
			put("mcrf cr%d,cr%d", CRFD(insn), CRFS(insn));
		return;
	case 16:
		branch_cond(insn, BC_LR);
		return;
	case 528:
		branch_cond(insn, BC_CTR);
		return;
	case 50:
		if (!reserved(insn, 0x03fff801))
			put("rfi");
		return;
	case 150:
		if (!reserved(insn, 0x03fff801))
			put("isync");
		return;
	case 33:
		if (a == b) {
			put("crnot %d,%d", d, a);
			return;
		}
		name = "crnor";
		break;
	case 129:
		name = "crandc";
		break;
	case 193:
		if (d == a && a == b) {
			put("crclr %d", d);
			return;
		}
		name = "crxor";
		break;
	case 225:
		name = "crnand";
		break;
	case 257:
		name = "crand";
		break;
	case 289:
		if (d == a && a == b) {
			put("crset %d", d);
			return;
		}
		name = "creqv";
		break;
	case 417:
		name = "crorc";
		break;
	case 449:
		if (a == b) {
			put("crmove %d,%d", d, a);
			return;
		}
		name = "cror";
		break;
	}
	if (name == NULL || RCBIT(insn))
		dot_long(insn);
	else
		put("%s %d,%d,%d", name, d, a, b);
}

/* **************************************************************************
 *
 *      Opcode 31:  integer and memory operations in X and XO form
 *
 **************************************************************************** */

enum xform {
	X_DAB,	      /*  lwzx rD,rA,rB:  rA may be 0  */
	X_FAB,	      /*  lfsx frD,rA,rB  */
	X_ASB,	      /*  and rA,rS,rB  */
	X_AS,	      /*  extsh rA,rS  */
	X_AB,	      /*  dcbf rA,rB:  rA may be 0  */
	X_B,	      /*  tlbie rB  */
	X_D,	      /*  mfmsr rD  */
	X_S,	      /*  mtmsr rS  */
	X_NONE,	      /*  sync  */
	XO_DAB,	      /*  add rD,rA,rB  */
	XO_DA,	      /*  neg rD,rA  */
	XO_DAB_NO_OE, /*  mulhw rD,rA,rB  */
	X_SPECIAL     /*  Handled one by one  */
};

static const struct {
	u16 xo;
	const char *name;
	enum xform form;
	bool rc; /*  Whether the Rc bit may be set  */
} ops31[] = {
	{ 0, "cmp", X_SPECIAL, false },	      { 4, "tw", X_SPECIAL, false },
	{ 8, "subfc", XO_DAB, true },	      { 10, "addc", XO_DAB, true },
	{ 11, "mulhwu", XO_DAB_NO_OE, true }, { 19, "mfcr", X_D, false },
	{ 20, "lwarx", X_DAB, false },	      { 23, "lwzx", X_DAB, false },
	{ 24, "slw", X_ASB, true },	      { 26, "cntlzw", X_AS, true },
	{ 28, "and", X_ASB, true },	      { 32, "cmpl", X_SPECIAL, false },
	{ 40, "subf", XO_DAB, true },	      { 54, "dcbst", X_AB, false },
	{ 55, "lwzux", X_DAB, false },	      { 60, "andc", X_ASB, true },
	{ 75, "mulhw", XO_DAB_NO_OE, true },  { 83, "mfmsr", X_D, false },
	{ 86, "dcbf", X_AB, false },	      { 87, "lbzx", X_DAB, false },
	{ 104, "neg", XO_DA, true },	      { 119, "lbzux", X_DAB, false },
	{ 124, "nor", X_ASB, true },	      { 136, "subfe", XO_DAB, true },
	{ 138, "adde", XO_DAB, true },	      { 144, "mtcrf", X_SPECIAL, false },
	{ 146, "mtmsr", X_S, false },	      { 150, "stwcx.", X_SPECIAL, true },
	{ 151, "stwx", X_DAB, false },	      { 183, "stwux", X_DAB, false },
	{ 200, "subfze", XO_DA, true },	      { 202, "addze", XO_DA, true },
	{ 210, "mtsr", X_SPECIAL, false },    { 215, "stbx", X_DAB, false },
	{ 232, "subfme", XO_DA, true },	      { 234, "addme", XO_DA, true },
	{ 235, "mullw", XO_DAB, true },	      { 242, "mtsrin", X_SPECIAL, false },
	{ 246, "dcbtst", X_AB, false },	      { 247, "stbux", X_DAB, false },
	{ 266, "add", XO_DAB, true },	      { 278, "dcbt", X_AB, false },
	{ 279, "lhzx", X_DAB, false },	      { 284, "eqv", X_ASB, true },
	{ 306, "tlbie", X_B, false },	      { 310, "eciwx", X_DAB, false },
	{ 311, "lhzux", X_DAB, false },	      { 316, "xor", X_ASB, true },
	{ 339, "mfspr", X_SPECIAL, false },   { 343, "lhax", X_DAB, false },
	{ 370, "tlbia", X_NONE, false },      { 371, "mftb", X_SPECIAL, false },
	{ 375, "lhaux", X_DAB, false },	      { 407, "sthx", X_DAB, false },
	{ 412, "orc", X_ASB, true },	      { 438, "ecowx", X_DAB, false },
	{ 439, "sthux", X_DAB, false },	      { 444, "or", X_SPECIAL, true },
	{ 459, "divwu", XO_DAB, true },	      { 467, "mtspr", X_SPECIAL, false },
	{ 470, "dcbi", X_AB, false },	      { 476, "nand", X_ASB, true },
	{ 491, "divw", XO_DAB, true },	      { 512, "mcrxr", X_SPECIAL, false },
	{ 533, "lswx", X_DAB, false },	      { 534, "lwbrx", X_DAB, false },
	{ 535, "lfsx", X_FAB, false },	      { 536, "srw", X_ASB, true },
	{ 566, "tlbsync", X_NONE, false },    { 567, "lfsux", X_FAB, false },
	{ 595, "mfsr", X_SPECIAL, false },    { 597, "lswi", X_SPECIAL, false },
	{ 598, "sync", X_NONE, false },	      { 599, "lfdx", X_FAB, false },
	{ 631, "lfdux", X_FAB, false },	      { 659, "mfsrin", X_SPECIAL, false },
	{ 661, "stswx", X_DAB, false },	      { 662, "stwbrx", X_DAB, false },
	{ 663, "stfsx", X_FAB, false },	      { 695, "stfsux", X_FAB, false },
	{ 725, "stswi", X_SPECIAL, false },   { 727, "stfdx", X_FAB, false },
	{ 759, "stfdux", X_FAB, false },      { 790, "lhbrx", X_DAB, false },
	{ 792, "sraw", X_ASB, true },	      { 824, "srawi", X_SPECIAL, true },
	{ 854, "eieio", X_NONE, false },      { 918, "sthbrx", X_DAB, false },
	{ 922, "extsh", X_AS, true },	      { 954, "extsb", X_AS, true },
	{ 982, "icbi", X_AB, false },	      { 983, "stfiwx", X_FAB, false },
	{ 1014, "dcbz", X_AB, false },
};

/*  The special purpose registers with mnemonics of their own  */
static const struct {
	u16 spr;
	const char *name;
} sprs[] = {
	{ 1, "xer" },	{ 8, "lr" },	{ 9, "ctr" },	{ 18, "dsisr" },
	{ 19, "dar" },	{ 22, "dec" },	{ 25, "sdr1" }, { 26, "srr0" },
	{ 27, "srr1" }, { 282, "ear" }, { 287, "pvr" },
};

static void move_spr(u32 insn, bool to)
{
	int spr = ((insn >> 16) & 31) | (((insn >> 11) & 31) << 5);
	int reg = RD(insn);
	unsigned int indx;

	for (indx = 0; indx < sizeof(sprs) / sizeof(sprs[0]); indx++) {
		if (sprs[indx].spr == spr) {
			/*  mtpvr does not exist  */
			if (to && spr == 287)
				break;
			put("m%s%s r%d", to ? "t" : "f", sprs[indx].name, reg);
			return;
		}
	}
	if (spr >= 272 && spr <= 275) {
		if (to)
			put("mtsprg %d,r%d", spr - 272, reg);
		else
			put("mfsprg r%d,%d", reg, spr - 272);
		return;
	}
	if (to && (spr == 284 || spr == 285)) {
		put("mttb%s r%d", spr == 285 ? "u" : "l", reg);
		return;
	}
	if (spr >= 528 && spr <= 543) {
		const char *bat = spr < 536 ? "i" : "d";
		const char *half = (spr % 2) ? "l" : "u";
		int number = (spr - 528) % 8 / 2;

		if (to)
			put("mt%sbat%s %d,r%d", bat, half, number, reg);
		else
			put("mf%sbat%s r%d,%d", bat, half, reg, number);
		return;
	}
	if (to)
		put("mtspr %d,r%d", spr, reg);
	else
		put("mfspr r%d,%d", reg, spr);
}

static void op31(u32 insn)
{
	int d = RD(insn), a = RA(insn), b = RB(insn);
	int xo = XO(insn);
	unsigned int indx;
	const char *name;

	for (indx = 0; indx < sizeof(ops31) / sizeof(ops31[0]); indx++) {
		enum xform form = ops31[indx].form;
		bool xo9 = form == XO_DAB || form == XO_DA || form == XO_DAB_NO_OE;

		if ((xo9 ? (xo & 0x1ff) : xo) != ops31[indx].xo)
			continue;
		if (form == XO_DAB_NO_OE && OEBIT(insn))
			continue;
		if (RCBIT(insn) && !ops31[indx].rc)
			break;
		name = ops31[indx].name;
		switch (form) {
		case X_DAB:
			put("%s r%d,", name, d);
			reg_or_0(a);
			put(",r%d", b);
			return;
		case X_FAB:
			put("%s f%d,", name, d);
			reg_or_0(a);
			put(",r%d", b);
			return;
		case X_ASB:
			if (xo == 124 && d == b) {
				mnem("not", insn);
				put("r%d,r%d", a, d);
				return;
			}
			mnem(name, insn);
			put("r%d,r%d,r%d", a, d, b);
			return;
		case X_AS:
			if (reserved(insn, 0x0000f800))
				return;
			mnem(name, insn);
			put("r%d,r%d", a, d);
			return;
		case X_AB:
			if (reserved(insn, 0x03e00000))
				return;
			put("%s ", name);
			reg_or_0(a);
			put(",r%d", b);
			return;
		case X_B:
			if (!reserved(insn, 0x03ff0000))
				put("%s r%d", name, b);
			return;
		case X_D:
		case X_S:
			if (!reserved(insn, 0x001ff800))
				put("%s r%d", name, d);
			return;
		case X_NONE:
			if (!reserved(insn, 0x03fff800))
				put("%s", name);
			return;
		case XO_DAB:
		case XO_DAB_NO_OE:
			put("%s%s%s r%d,r%d,r%d", name, OEBIT(insn) ? "o" : "",
			    RCBIT(insn) ? "." : "", d, a, b);
			return;
		case XO_DA:
			if (reserved(insn, 0x0000f800))
				return;
			put("%s%s%s r%d,r%d", name, OEBIT(insn) ? "o" : "", RCBIT(insn) ? "." : "",
			    d, a);
			return;
		case X_SPECIAL:
			break;
		}

		switch (xo) {
		case 0:
		case 32:
			/*  cmp crfD,L,rA,rB:  L must be 0 on 32-bit  */
			if (insn & 0x00600000)
				break;
			put("%s ", xo == 0 ? "cmpw" : "cmplw");
			crf_comma(CRFD(insn));
			put("r%d,r%d", a, b);
			return;
		case 4:
			if (d == 31 && a == 0 && b == 0)
				put("trap");
			else
				put("tw %d,r%d,r%d", d, a, b);
			return;
		case 144:
			if (reserved(insn, 0x00100800))
				return;
			if (((insn >> 12) & 0xff) == 0xff)
				put("mtcr r%d", d);
			else
				put("mtcrf 0x%x,r%d", (insn >> 12) & 0xff, d);
			return;
		case 150:
			if (!RCBIT(insn))
				break;
			put("stwcx. r%d,", d);
			reg_or_0(a);
			put(",r%d", b);
			return;
		case 210:
			if (!reserved(insn, 0x0010f800))
				put("mtsr %d,r%d", a & 15, d);
			return;
		case 242:
			if (!reserved(insn, 0x001f0000))
				put("mtsrin r%d,r%d", d, b);
			return;
		case 595:
			if (!reserved(insn, 0x0010f800))
				put("mfsr r%d,%d", d, a & 15);
			return;
		case 659:
			if (!reserved(insn, 0x001f0000))
				put("mfsrin r%d,r%d", d, b);
			return;
		case 339:
			move_spr(insn, false);
			return;
		case 467:
			move_spr(insn, true);
			return;
		case 371: {
			int tbr = a | (b << 5);

			if (tbr == 268)
				put("mftb r%d", d);
			else if (tbr == 269)
				put("mftbu r%d", d);
			else
				put("mftb r%d,%d", d, tbr);
		}
			return;
		case 444:
			if (d == b) {
				mnem("mr", insn);
				put("r%d,r%d", a, d);
			} else {
				mnem("or", insn);
				put("r%d,r%d,r%d", a, d, b);
			}
			return;
		case 512:
			if (!reserved(insn, 0x007ff800))
				put("mcrxr cr%d", CRFD(insn));
			return;
		case 597:
		case 725:
			put("%s r%d,", name, d);
			reg_or_0(a);
			put(",%d", b ? b : 32);
			return;
		case 824:
			mnem("srawi", insn);
			put("r%d,r%d,%d", a, d, b);
			return;
		}
		break;
	}
	dot_long(insn);
}

/* **************************************************************************
 *
 *      Opcodes 59 and 63:  floating point arithmetic
 *
 **************************************************************************** */

static void op_float(u32 insn, bool single)
{
	int d = RD(insn), a = RA(insn), b = RB(insn), c = RC(insn);
	const char *s = single ? "s" : "";
	const char *rc = RCBIT(insn) ? "." : "";
	const char *name = NULL;

	/*  A form:  the low 5 bits of XO  */
	switch (ME(insn)) {
	case 18:
		name = "fdiv";
		break;
	case 20:
		name = "fsub";
		break;
	case 21:
		name = "fadd";
		break;
	case 25:
		if (b == 0) {
			put("fmul%s%s f%d,f%d,f%d", s, rc, d, a, c);
			return;
		}
		break;
	case 22:
		if (a == 0 && c == 0) {
			put("fsqrt%s%s f%d,f%d", s, rc, d, b);
			return;
		}
		break;
	case 24:
		if (single && a == 0 && c == 0) {
			put("fres%s f%d,f%d", rc, d, b);
			return;
		}
		break;
	case 26:
		if (!single && a == 0 && c == 0) {
			put("frsqrte%s f%d,f%d", rc, d, b);
			return;
		}
		break;
	case 23:
		if (!single) {
			put("fsel%s f%d,f%d,f%d,f%d", rc, d, a, c, b);
			return;
		}
		break;
	case 28:
	case 29:
	case 30:
	case 31: {
		static const char *names[] = { "fmsub", "fmadd", "fnmsub", "fnmadd" };
		put("%s%s%s f%d,f%d,f%d,f%d", names[ME(insn) - 28], s, rc, d, a, c, b);
		return;
	}
	}
	if (name != NULL) {
		if (c == 0) {
			put("%s%s%s f%d,f%d,f%d", name, s, rc, d, a, b);
			return;
		}
		dot_long(insn);
		return;
	}
	if (single) {
		dot_long(insn);
		return;
	}

	/*  X form.  Those with one operand have 0 for frA.  */
	switch (XO(insn)) {
	case 12:
	case 14:
	case 15:
	case 40:
	case 72:
	case 136:
	case 264:
		if (reserved(insn, 0x001f0000))
			return;
		break;
	case 38:
	case 70:
	case 583:
		if (reserved(insn, 0x001ff800))
			return;
		break;
	case 64:
		if (reserved(insn, 0x0063f801))
			return;
		break;
	case 134:
		if (reserved(insn, 0x007f0800))
			return;
		break;
	case 711:
		if (reserved(insn, 0x02010000))
			return;
		break;
	}
	switch (XO(insn)) {
	case 0:
	case 32:
		if (RCBIT(insn) || (insn & 0x00600000))
			break;
		put("fcmp%s cr%d,f%d,f%d", XO(insn) ? "o" : "u", CRFD(insn), a, b);
		return;
	case 12:
		put("frsp%s f%d,f%d", rc, d, b);
		return;
	case 14:
		put("fctiw%s f%d,f%d", rc, d, b);
		return;
	case 15:
		put("fctiwz%s f%d,f%d", rc, d, b);
		return;
	case 38:
		put("mtfsb1%s %d", rc, d);
		return;
	case 40:
		put("fneg%s f%d,f%d", rc, d, b);
		return;
	case 64:
		put("mcrfs cr%d,cr%d", CRFD(insn), CRFS(insn));
		return;
	case 70:
		put("mtfsb0%s %d", rc, d);
		return;
	case 72:
		put("fmr%s f%d,f%d", rc, d, b);
		return;
	case 134:
		put("mtfsfi%s cr%d,%d", rc, CRFD(insn), (insn >> 12) & 15);
		return;
	case 136:
		put("fnabs%s f%d,f%d", rc, d, b);
		return;
	case 264:
		put("fabs%s f%d,f%d", rc, d, b);
		return;
	case 583:
		put("mffs%s f%d", rc, d);
		return;
	case 711:
		put("mtfsf%s 0x%x,f%d", rc, (insn >> 17) & 0xff, b);
		return;
	}
	dot_long(insn);
}

/* **************************************************************************
 *
 *      Rotates
 *
 **************************************************************************** */

static void rotate(u32 insn)
{
	int s = RD(insn), a = RA(insn), sh = RB(insn);
	int mb = MB(insn), me = ME(insn);

	switch (OP(insn)) {
	case 20:
		mnem("rlwimi", insn);
		put("r%d,r%d,%d,%d,%d", a, s, sh, mb, me);
		return;
	case 23:
		if (mb == 0 && me == 31) {
			mnem("rotlw", insn);
			put("r%d,r%d,r%d", a, s, sh);
		} else {
			mnem("rlwnm", insn);
			put("r%d,r%d,r%d,%d,%d", a, s, sh, mb, me);
		}
		return;
	}
	/*  rlwinm  */
	if (mb == 0 && me == 31) {
		mnem("rotlwi", insn);
		put("r%d,r%d,%d", a, s, sh);
	} else if (mb == 0 && me == 31 - sh) {
		mnem("slwi", insn);
		put("r%d,r%d,%d", a, s, sh);
	} else if (me == 31 && sh != 0 && mb == 32 - sh) {
		mnem("srwi", insn);
		put("r%d,r%d,%d", a, s, mb);
	} else if (sh == 0 && me == 31) {
		mnem("clrlwi", insn);
		put("r%d,r%d,%d", a, s, mb);
	} else if (sh == 0 && mb == 0) {
		mnem("clrrwi", insn);
		put("r%d,r%d,%d", a, s, 31 - me);
	} else {
		mnem("rlwinm", insn);
		put("r%d,r%d,%d,%d,%d", a, s, sh, mb, me);
	}
}

/* **************************************************************************
 *
 *      All instructions
 *
 **************************************************************************** */

static const char *mem_names[] = { "lwz", "lwzu", "lbz", "lbzu", "stw",	 "stwu",  "stb",  "stbu",
				   "lhz", "lhzu", "lha", "lhau", "sth",	 "sthu",  "lmw",  "stmw",
				   "lfs", "lfsu", "lfd", "lfdu", "stfs", "stfsu", "stfd", "stfdu" };

void ppc_disassemble(u32 insn, char *buf, size_t size)
{
	int d = RD(insn), a = RA(insn);
	int op = OP(insn);

	out = buf;
	room = size;
	if (size > 0)
		*buf = 0;

	switch (op) {
	case 3:
		put("twi %d,r%d,%d", d, a, SIMM(insn));
		return;
	case 7:
		put("mulli r%d,r%d,%d", d, a, SIMM(insn));
		return;
	case 8:
		put("subfic r%d,r%d,%d", d, a, SIMM(insn));
		return;
	case 10:
	case 11:
		if (insn & 0x00600000) {
			dot_long(insn);
			return;
		}
		put("%s ", op == 10 ? "cmplwi" : "cmpwi");
		crf_comma(CRFD(insn));
		if (op == 10)
			put("r%d,%u", a, UIMM(insn));
		else
			put("r%d,%d", a, SIMM(insn));
		return;
	case 12:
	case 13:
		put("addic%s r%d,r%d,%d", op == 13 ? "." : "", d, a, SIMM(insn));
		return;
	case 14:
		if (a == 0)
			put("li r%d,%d", d, SIMM(insn));
		else
			put("addi r%d,r%d,%d", d, a, SIMM(insn));
		return;
	case 15:
		if (a == 0)
			put("lis r%d,0x%x", d, UIMM(insn));
		else
			put("addis r%d,r%d,0x%x", d, a, UIMM(insn));
		return;
	case 16:
		branch_cond(insn, BC_REL);
		return;
	case 17:
		if ((insn & 0x03ffffff) == 2)
			put("sc");
		else
			dot_long(insn);
		return;
	case 18:
		branch(insn);
		return;
	case 19:
		op19(insn);
		return;
	case 20:
	case 21:
	case 23:
		rotate(insn);
		return;
	case 24:
		if (insn == 0x60000000) {
			put("nop");
			return;
		}
		/* fall through */
	case 25:
	case 26:
	case 27:
	case 28:
	case 29: {
		static const char *names[] = { "ori", "oris", "xori", "xoris", "andi.", "andis." };
		put("%s r%d,r%d,0x%x", names[op - 24], a, d, UIMM(insn));
	}
		return;
	case 31:
		op31(insn);
		return;
	case 59:
		op_float(insn, true);
		return;
	case 63:
		op_float(insn, false);
		return;
	}
	if (op >= 32 && op <= 55) {
		put("%s %s%d,%d(", mem_names[op - 32], op >= 48 ? "f" : "r", d, SIMM(insn));
		reg_or_0(a);
		put(")");
		return;
	}
	dot_long(insn);
}
