#!/bin/sh
#  detok -s -i decompiles FCode blocks whose header length does not match
#  (up to end0) and PCI images whose length exceeds the file, so toke
#  reassembles a valid image with recalculated lengths and checksum.
#  Genuinely truncated FCode (no end0) still falls back to emit-byte.
set -e

#  1. Huge FCode length (0x80000013) in a 512-byte PCI ROM
detok -s -i tests/RomHeaders/DtkHugeFCodeLength.rom > huge.fth
grep -q 'pci-header' huge.fth
grep -q '^start1$' huge.fth
grep -q '" hi" type' huge.fth
grep -q '^fcode-end$' huge.fth
grep -q '^pci-header-end$' huge.fth
if grep -q 'emit-byte' huge.fth; then exit 1; fi
if grep -q 'fcode-checksum' huge.fth; then exit 1; fi
toke -o huge.out huge.fth > huge.log
romheaders huge.out > huge.hdr
detok huge.out | grep -q 'checksum:.*(Ok)'
detok huge.out | grep -q '( 19 bytes)'
detok -s huge.out > huge2.fth
toke -o huge2.out huge2.fth > huge2.log
cmp huge.out huge2.out

#  2. Short FCode length (4 bytes) in a 512-byte PCI ROM
detok -s -i tests/RomHeaders/DtkShortFCodeLength.rom > short.fth
grep -q '" hi" type' short.fth
if grep -q 'emit-byte' short.fth; then exit 1; fi
toke -o short.out short.fth > short.log
cmp huge.out short.out

#  3. Both PCI image length (4 blocks = 2048 bytes) and FCode length
#     exceed the 512-byte file, as in reduced PowerPC Mac GPU ROMs.
cp tests/RomHeaders/DtkHugeFCodeLength.rom trunc.rom
printf '\004\000' | dd of=trunc.rom bs=1 seek=$((0x1c + 0x10)) conv=notrunc 2>/dev/null
detok -s -i trunc.rom > trunc.fth
grep -q 'PCI image length (2048) was ignored' trunc.fth
grep -q 'FCode length (2147483667) was ignored (actual 19)' trunc.fth
grep -q 'pci-header' trunc.fth
grep -q '" hi" type' trunc.fth
grep -q '^pci-header-end$' trunc.fth
if grep -q 'emit-byte' trunc.fth; then exit 1; fi
toke -o trunc.out trunc.fth > trunc.log
romheaders trunc.out > trunc.hdr
cmp huge.out trunc.out

#  4. PCI image length shorter than the FCode block inside the file
#     (e.g. Image Length = 1 block = 512 bytes, but a ~650-byte FCode
#     program extends past byte 512 in a 1024-byte file).
{
	s=$(printf '%0200d' 0 | tr '0' 'x')
	printf 'tokenizer[ 8086 100e 20000 pci-header ]tokenizer\n'
	printf 'start1\nheaders\n: pad\n'
	printf '   " %s" drop\n' "$s"
	printf '   " %s" drop\n' "$s"
	printf '   " %s" drop\n' "$s"
	printf ';\nfcode-end\npci-header-end\n'
} > big.fth
toke -o big.rom big.fth > big.log
#  Shrink Image Length in PCIR from 2 blocks (1024) to 1 block (512)
cp big.rom shortpci.rom
printf '\001\000' | dd of=shortpci.rom bs=1 seek=$((0x1c + 0x10)) conv=notrunc 2>/dev/null
detok -s -i shortpci.rom > shortpci.fth
grep -q 'PCI image length (512) was ignored' shortpci.fth
grep -q 'pci-header' shortpci.fth
grep -q '^start1$' shortpci.fth
grep -q '^pci-header-end$' shortpci.fth
if grep -q 'emit-byte' shortpci.fth; then exit 1; fi
toke -o shortpci.out shortpci.fth > shortpci.log
cmp big.rom shortpci.out

#  5. Genuinely truncated FCode (no end0 before EOF) must stay emit-byte
printf '\361\010\000\000\000\000\000\040\265\010\000\267\022\002hi' > cut.fc
detok -s -i cut.fc > cut.fth
grep -q 'The FCode does not end with end0;  the FCode block follows byte by byte\.' cut.fth
grep -q 'emit-byte' cut.fth
toke -o cut.out cut.fth > cut.log
cmp cut.fc cut.out
