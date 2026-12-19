/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef FCODE_CHECKSUM_H
#define FCODE_CHECKSUM_H

#include "types.h"

/* IEEE 1275-1994 section 5.2.2.5 discards carry. Sun folds it back
 * into the low word, including any carry produced by the first fold.
 */
static inline u16 sun_checksum(u32 sum)
{
	sum = (sum & 0xffff) + (sum >> 16);
	return (sum & 0xffff) + (sum >> 16);
}

#endif
