/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  ppcdis.h - disassemble PowerPC instructions
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; version 2 of the License.
 *
 */

#ifndef _UTILS_DETOK_PPCDIS_H
#define _UTILS_DETOK_PPCDIS_H

#include <stddef.h>
#include "types.h"

void ppc_disassemble(u32 insn, char *buf, size_t size);

#endif				/*  _UTILS_DETOK_PPCDIS_H  */
