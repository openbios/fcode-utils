#!/bin/sh
#  detok -i must decode past a bogus FCode length even when the header's
#  FCode length or PCI image length exceeds the size of the file.
set -e

#  Huge FCode length (0x80000013) in a 512-byte PCI ROM
detok -i tests/RomHeaders/DtkHugeFCodeLength.rom > huge.txt
grep -q '(not checked)' huge.txt
grep -q 'Ignoring the FCode length\.' huge.txt
grep -q '" hi"' huge.txt
grep -q '^end0 ' huge.txt
if grep -q 'Premature' huge.txt; then exit 1; fi

#  Short FCode length (4 bytes) in a 512-byte PCI ROM
detok -i tests/RomHeaders/DtkShortFCodeLength.rom > short.txt
grep -q 'Ignoring the FCode length\.' short.txt
grep -q '" hi"' short.txt
grep -q '^end0 ' short.txt

#  Both PCI image length (4 blocks = 2048 bytes) and FCode length exceed
#  the 512-byte file, as in reduced PowerPC Mac GPU ROMs.
cp tests/RomHeaders/DtkHugeFCodeLength.rom trunc.rom
printf '\004\000' | dd of=trunc.rom bs=1 seek=$((0x1c + 0x10)) conv=notrunc 2>/dev/null
detok -i trunc.rom > trunc.txt
grep -q '(not checked)' trunc.txt
grep -q 'Ignoring the FCode length\.' trunc.txt
grep -q 'PCI Image extends past end of file\.' trunc.txt
grep -q '" hi"' trunc.txt
grep -q '^end0 ' trunc.txt
if grep -q 'Premature' trunc.txt; then exit 1; fi
