#!/usr/bin/env python3
#
#  Generate MacRom.bin, a synthetic boot ROM in the layout macrom reads
#  (see the comment at the top of macrom/macrom.c):  a loader block with
#  four entries, a compressed Forth kernel and FCode program, two
#  compressed items and some data;  and MacRomOld.bin, in the layout of
#  older ROMs, an XCOFF file with a kernel, a program and four items that
#  are not compressed.  Run it in this directory to regenerate the files.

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

# The layout of older ROMs.  The program defines  double  as 0x800 and has
# the version;  the items use it.
old_body = (bytes.fromhex('ca') + name('double') + bytes.fromhex('08 00')
            + bytes.fromhex('b7 47 1e c2')
            + bytes.fromhex('12') + name('Open Firmware, 2.0.3')
            + bytes.fromhex('90 00'))
old_items = [
    # the first one has no previous item
    (0x0001106b, 0xffffffff,
     fcode(bytes.fromhex('12') + name('first') + bytes.fromhex('02 01 a7 08 00 46 00'))),
    # no FCode header, but a name
    (0xffffffff, 0x0000000a,
     bytes.fromhex('12') + name('a/b') + bytes.fromhex('02 01 00')),
    # no name
    (0xffffffff, 0x00000002, fcode(bytes.fromhex('a7 08 00 46 00'))),
    (0x47541002, 0x00030000,
     fcode(bytes.fromhex('12') + name('last') + bytes.fromhex('02 01 00'))),
]
text = bytearray(kernel + fcode(old_body))
text += bytes(-len(text) % 4 + 4)               # and an empty word
previous = None
for pci, class_code, data in old_items:
    link = 0 if previous is None else previous - len(text)
    previous = len(text)
    text += struct.pack('>iIII', link, pci, class_code, 0) + data
    text += bytes(-len(text) % 4)
xcoff = struct.pack('>HH4sIIHH', 0x01df, 1, b'date', 0, 0, 0, 0)
xcoff += struct.pack('>8sIIIIIIHHI', b'.text', 0, 0, len(text), 60, 0, 0, 0, 0, 0x20)
with open('MacRomOld.bin', 'wb') as f:
    f.write(bytes(0x10000) + xcoff + text + bytes(0x100))
