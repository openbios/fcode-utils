#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
# Synthetic OpenBoot images. No vendor firmware is needed.
set -eu

put() {
	dd of=sun.bin bs=1 seek="$1" conv=notrunc 2>/dev/null
}

# An execution token is a scaled offset from the kernel at 0x400.
xt() {
	n=$(($1 / unit))
	printf '%b' "\\0$(printf '%03o' $((n / 256)))\\0$(printf '%03o' $((n % 256)))"
}

# Use both forms of device naming and include padding in the FCode length.
cat > dev.fth <<'END'
version1
tokenizer[ 3 fcode-format ]tokenizer
offset16
" cg/test" xdrstring " name" attribute
tokenizer[ 0 emit-byte ]tokenizer
fcode-end
END
toke -o dev.fc dev.fth
# The 512 ones contribute 0x14c00. " abc" device-name adds 0x13e.
{
	printf '\361\003\115\077\000\000\002\020\022\003abc\002\001'
	i=0
	while [ "$i" -lt 512 ]; do
		printf '\246'
		i=$((i + 1))
	done
	printf '\000'
} > carry.fc

for unit in 4 16; do
	dd if=/dev/zero of=sun.bin bs=4096 count=1 2>/dev/null
	printf '\020\001\004\007\000\000\000\003\000\000\000\002\000\002\000\031' | put 0
	put 32 < dev.fc
	put 128 < carry.fc
	# Invalid checksum and a length crossing into the kernel.
	printf '\361\003\000\001\000\000\000\011\000' | put 768
	printf '\361\003\000\000\000\000\001\000' | put 800

	printf '\060\200' | put 1024
	if [ "$unit" = 4 ]; then lit=252; else lit=304; fi
	printf '(lit)\205\000\000' | put $((1024 + lit - 8))
	{ printf 'end0\304'; xt "$lit"; } | put $((1024 + 352 - 7))
	{ printf 'ferror\206'; xt 352; } | put $((1024 + 384 - 9))
	{ printf 'start1\206'; xt 384; } | put $((1024 + 416 - 9))
	{ printf 'dup\203'; xt 416; } | put $((1024 + 448 - 6))
	{ xt 768; xt 1312; xt 1856; } | put $((1024 + 512))
	{ xt 352; xt 384; } | put $((1024 + 768))
	xt 416 | put $((1024 + 768 + 2 * 241))
	xt 448 | put $((1024 + 768 + 2 * 71))

	out="sun $unit"
	dump-sparc-rom -v -d "$out" sun.bin > result
	grep -q 'OpenBoot 2.25' result
	grep -q '2 FCode programs' result
	grep -q '^0x047 dup$' "$out/kernel.fcodes"
	grep -q '0x000005c0 .* dup$' "$out/kernel.words"
	cmp dev.fc "$out/00000020-cg_test.fc"
	cmp carry.fc "$out/00000080-abc.fc"
	grep -q 'version1' "$out/00000020-cg_test.DeTok"
	grep -q 'Ok, Sun style' "$out/00000080-abc.DeTok"
	grep -q 'device-name' "$out/00000080-abc.fth"
	if grep -q 'Invalid FCode start' "$out/00000020-cg_test.DeTok"; then exit 1; fi
	awk '$1 ~ /^0x/ { print $3 }' "$out/layout.txt" |
	while read -r file; do cat "$out/$file"; done > joined
	cmp sun.bin joined
done

# Preserve the valid programs when the last table has been cut short.
dd if=sun.bin of=short.bin bs=1024 count=3 2>/dev/null
status=0
sparcrom -d short short.bin > result 2>diagnostic || status=$?
[ "$status" = 2 ]
grep -q 'cannot locate FCode tables' diagnostic
cmp carry.fc short/00000080-abc.fc
[ ! -f short/kernel.fcodes ]
if sparcrom dev.fc > result 2>diagnostic; then exit 1; fi

# Simulate a dump with three copies of one page per 32 KiB bank.
dd if=/dev/zero of=mirror.bin bs=32768 count=2 2>/dev/null
dd if=sun.bin of=mirror.bin conv=notrunc 2>/dev/null
status=0
dump-sparc-rom -d mirror mirror.bin > result 2>diagnostic || status=$?
[ "$status" = 2 ]
grep -q 'repeated 8 KiB' diagnostic
[ ! -f mirror/kernel.words ]
[ ! -f mirror/kernel.fcodes ]
cmp carry.fc mirror/00000080-abc.fc

# Pack literal codes LSB-first to exercise width changes and an unaligned
# clear. No Sun firmware or external compressor is needed.
pack_lzw() {
	od -An -v -tu1 | LC_ALL=C awk '
	function code(x) {
		buf += x * 2^bits
		bits += width
		while (bits >= 8) {
			printf "%c", buf % 256
			buf = int(buf / 256)
			bits -= 8
		}
	}
	BEGIN { printf "%c%c%c", 31, 158, 14; width = 9 }
	{
		for (i = 1; i <= NF; i++) {
			code($i)
			if (++n + 257 == 2^width) width++
			if (n == 911) { code(256); n = 0; width = 9 }
		}
	}
	END { code(257); if (bits) printf "%c", buf }'
}

pack_lzw < sun.bin > packed
sparcrom -d expanded packed > result
grep -q 'Sun LZW' result
cmp expanded/kernel.bin "sun 16/kernel.bin"

# Build a 32-bit dictionary. Tables at 0x200, 0x620 and 0xa40.
dd if=/dev/zero of=sun.bin bs=4096 count=1 2>/dev/null
printf '\060\200' | put 0
printf 'end0\304\0\0\0\0' | put 55
printf 'ferror\206\0\0\0\100' | put 85
printf 'start1\206\0\0\0\140' | put 117
printf '\0\0\002\0\0\0\006\040\0\0\012\100' | put 256
printf '\0\0\0\100\0\0\0\140' | put 512
printf '\0\0\0\200' | put 1476
pack_lzw < sun.bin > packed

# Every OBMD header is 32 bytes. Use padded slots, as in a flash bank.
dd if=/dev/zero of=dropins bs=8192 count=1 2>/dev/null
dropin() {
	dd of=dropins bs=1 seek="$1" conv=notrunc 2>/dev/null
}
printf 'OBMD\0\0\027\340' | dropin 0
printf 'bootprom' | dropin 16
printf 'COMP\0\0\0\0\0\0\0\0\0\0\020\0' | dropin 32
dropin 48 < packed

# An initializer installs a private token used by a sibling driver.
cat > init.fth <<'END'
start1
external
: sun-test 1 ;
['] sun-test 0 h# 600 set-token
fcode-end
END
toke -o init.fc init.fth
printf 'OBMD\0\0\003\340' | dropin 6144
printf '.init' | dropin 6160
dropin 6176 < init.fc
printf 'OBMD\0\0\003\340' | dropin 7168
printf 'test/dev' | dropin 7184
printf '\361\010\0\006\0\0\0\013\006\0\0' > private.fc
dropin 7200 < private.fc
dump-sparc-rom -v -d "sun obmd" dropins > result
grep -q '3 modules, 1 kernel, 2 FCode programs' result
cmp sun.bin "sun obmd/00000030-kernel.bin"
grep -q '^0x0f1 start1$' "sun obmd/00000030-kernel.fcodes"
grep -q '^0x600 sun-test$' "sun obmd/private.fcodes"
grep -q 'sun-test ( 0x600 )' "sun obmd/00001c20-test_dev.DeTok"
cmp private.fc "sun obmd/00001c20-test_dev.fc"

# OBP 3.x has an unwrapped LZW stream inside the loader.
printf 'OBP\0\0\0\0\0\0\0\0\0\003\032\0\177' | dropin 16
printf 'load' | dropin 32
sparcrom -d loader dropins > result
grep -q 'OpenBoot 3.26.0' result
cmp sun.bin loader/00000030-kernel.bin
printf 'bootprom' | dropin 16
printf 'COMP' | dropin 32

# A damaged COMP stream must not consume the next record or discard it.
printf '\037\236\016\377\001' | dropin 48
status=0
sparcrom -d damaged dropins > result 2>diagnostic || status=$?
[ "$status" = 2 ]
grep -q 'invalid compressed bootprom' diagnostic
cmp private.fc damaged/00001c20-test_dev.fc
printf 'OBMD\377\377\377\377' | dropin 0
if sparcrom dropins > result 2>diagnostic; then exit 1; fi
grep -q 'truncated OBMD' diagnostic
