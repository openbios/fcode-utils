/*
 *                     OpenBIOS - free your system!
 *                        ( FCode detokenizer )
 *
 *  report.h - a report of the tokens an FCode block defines and uses
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; version 2 of the License.
 *
 */

#ifndef _UTILS_DETOK_REPORT_H
#define _UTILS_DETOK_REPORT_H

#include "types.h"

enum report_how { REPORT_HEADERLESS, REPORT_NAMED, REPORT_EXTERNAL };

extern bool show_report;

void report_reset(void);
void report_use(u16 number);
void report_define(u16 number, enum report_how how);
void report_print(void);

#endif				/*  _UTILS_DETOK_REPORT_H  */
