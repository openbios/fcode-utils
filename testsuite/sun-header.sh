#!/bin/sh
# 512 copies of "1" (0xa6) sum to 0x14c00. Only Sun folds the carry.
set -e
body() {
	i=0
	while [ "$i" -lt 512 ]; do
		printf '\246'
		i=$((i + 1))
	done
	printf '\000'
}
{
	printf '\361\003\114\001\000\000\002\011'
	body
	printf '\361\010\114\000\000\000\002\011'
	body
} > sun.fc
detok sun.fc > sun.txt
grep -q '0x4c01 (Ok, Sun style)' sun.txt
grep -q '0x4c00 (Ok)' sun.txt
detok -s sun.fc > sun.fth
grep -q '3 fcode-format' sun.fth
grep -q 'Sun-Style-Checksum' sun.fth
if grep -q emit-byte sun.fth; then exit 1; fi
toke -o sun.out sun.fth > sun.log
cmp sun.fc sun.out

printf '\361\003\000\001\000\000\000\011\000' > bad.fc
detok -s bad.fc | grep -q 'checksum is wrong'
