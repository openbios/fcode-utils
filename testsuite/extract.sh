#!/bin/sh
set -e
rom=tests/RomHeaders/OpenFirmware.rom
dd if="$rom" of=program bs=1 skip=128 count=19 2>/dev/null
dd if="$rom" of=prefix bs=1 count=147 2>/dev/null
romheaders -x "$rom" > out
cmp program out
romheaders -X "$rom" > out
cmp prefix out
romheaders -x -i 2 "$rom" > out
cmp program out
romheaders -x prefix > out
cmp program out
romheaders -x program > out
cmp program out

reject() {
	if romheaders "$@" > out 2> err; then exit 1; fi
	test ! -s out
}
reject -x -i 3 "$rom"
for bad in tests/RomHeaders/Dtk*.rom tests/RomHeaders/MultiImage.rom; do
	reject -x "$bad"
done
# The first block must not extend into the next image.
cp "$rom" overlap
printf '\000\000\001\201' | dd of=overlap bs=1 seek=132 conv=notrunc 2>/dev/null
reject -x overlap
