#!/usr/bin/env python3
#
#  Generate MacRom.bin, a synthetic boot ROM in the layout macrom reads
#  (see the comment at the top of macrom/macrom.c):  a loader block with
#  four entries, a compressed Forth kernel and FCode program, two
#  compressed items and some data.  Run it in this directory to
#  regenerate the file.

import struct

ROM_SIZE = 0x10000
BLOCK = 0x1000


def lzss(data):
    """Compress like the ROM:  4 KB ring of spaces written from 0xfee,
    flag bytes low bit first (1 for a literal), references of 3 to 18
    bytes.  A reference never overlaps the bytes it writes."""
    ring = bytearray(b' ' * 4096)
    r = 0xfee
    out = bytearray()
    i = 0
    while i < len(data):
        flags = 0
        group = bytearray()
        for bit in range(8):
            if i >= len(data):
                break
            best_len, best_pos = 0, 0
            for pos in range(4096):
                if ring[pos] != data[i]:
                    continue
                limit = min(18, len(data) - i, (r - pos) & 0xfff)
                n = 0
                while n < limit and ring[(pos + n) & 0xfff] == data[i + n]:
                    n += 1
                if n > best_len:
                    best_len, best_pos = n, pos
            if best_len >= 3:
                group += bytes([best_pos & 0xff,
                                ((best_pos >> 4) & 0xf0) | (best_len - 3)])
                chunk = data[i:i + best_len]
            else:
                flags |= 1 << bit
                group.append(data[i])
                chunk = data[i:i + 1]
            for c in chunk:
                ring[r] = c
                r = (r + 1) & 0xfff
            i += len(chunk)
        out.append(flags)
        out += group
    return bytes(out)


def fcode(body):
    """An FCode program:  version1 header and body."""
    length = 8 + len(body)
    return struct.pack('>BBHI', 0xfd, 0x08, sum(body) & 0xffff,
                       length) + body


def name(s):
    return bytes([len(s)]) + s.encode()


def header(link, token, word):
    """A dictionary header of the Forth kernel, and a word of code."""
    h = struct.pack('>iBBH', link, 0x84, 0xb7, token) + name(word)
    h += bytes(-len(h) % 4)
    return h + bytes.fromhex('4e800020')        # blr


# The kernel:  some code, then headers.  0x27 has two names, of which
# the first is kept;  a word with token 0 has no FCode.
kernel = bytes.fromhex('7c0802a6') * 4
for token, word in ((0x10ab, '4'), (0x047, 'dup'), (0x027, 'lshift'),
                    (0x027, '<<'), (0x000, 'cold'), (0x1207, 'true')):
    kernel += header(-0x20, token, word)

# The Open Firmware program:  1 constant /c, as the standard 0x5a;
# : double  dup 4 drop + ;  as 0x1200 (f4 before a 16-bit number), and
# a long string, which compresses.
of_body = (bytes.fromhex('a6 ca') + name('/c') + bytes.fromhex('5a ba')
           + bytes.fromhex('ca') + name('double') + bytes.fromhex('f4 12 00')
           + bytes.fromhex('b7 47 f4 10 ab 46 1e c2')
           + bytes.fromhex('12') + name('macrom ' * 8) + bytes.fromhex('46')
           + bytes.fromhex('00'))
openfirmware = fcode(of_body)
entry2 = kernel + openfirmware

# The items:  a device's FCode program after 16 bytes (a size, PCI
# vendor and device, class code), which uses  double  and  true ;  and
# one without an FCode header.
dev_body = (bytes.fromhex('a7 f4 12 00 f4 12 07 46 46')
            + bytes.fromhex('12') + name('test-device') + bytes.fromhex('46')
            + bytes.fromhex('00'))
dev = fcode(dev_body)
items = [('test-device',
          struct.pack('>IIII', len(dev), 0x0001106b, 0xffffffff, 0) + dev),
         ('bare/item',
          struct.pack('>IIII', 0, 0xffffffff, 0x000c0310, 0)
          + bytes.fromhex('a6 a7 1e 46 00'))]

rom = bytearray(ROM_SIZE)


def put(at, data):
    assert at + len(data) <= ROM_SIZE
    rom[at:at + len(data)] = data


base = BLOCK + 8
entries = []

entries.append((1, 0x100))                      # the loader block

at = 0x2000                                     # compressed, 32-aligned
packed = lzss(entry2)
put(at, packed)
entries.append(((at - base) | 1, len(packed)))

at = 0x4000                                     # items
item_start = at
for item_name, data in items:
    packed = lzss(data)
    put(at, struct.pack('>I', 32 + len(packed))
        + item_name.encode().ljust(28, b'\0') + packed)
    at += 32 + len(packed)
entries.append(((item_start - base) | 1, at - item_start))

at = 0x6000                                     # data
put(at, bytes(range(64)))
entries.append((at - base, 64))

block = struct.pack('>II', 0x48000030, 0x000494f1)
block += struct.pack('>II', 0x20261219, ROM_SIZE)
for off, length in entries:
    block += struct.pack('>II', off, length)
block += struct.pack('>II', 0, 0)
put(BLOCK, block)

with open('MacRom.bin', 'wb') as f:
    f.write(rom)
