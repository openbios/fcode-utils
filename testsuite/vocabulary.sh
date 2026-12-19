#!/bin/sh
set -e
cat > words.fth <<'EOF'
start1
headers
0 value counter
: sample invert lshift fcode-revision d+ d- encode-int property
  u#> u# u#s #> # #s to counter ;
fcode-end
EOF
toke -o words.fc words.fth > words.log
detok words.fc > default.txt
detok -2 -3 words.fc > modern.txt
cmp default.txt modern.txt
detok -2 -v words.fc > old.txt
for pair in 'version 087' 'x+ 0d8' 'x- 0d9' 'attribute 110' 'xdrint 111' \
    '#> 097' '# 099' '#s 09a' 'b(is) 0c3'; do
	set -- $pair
	grep -Fq "$1 ( 0x$2 )" old.txt
done
detok -2s words.fc > old.fth
grep -q 'not << version x+ x- xdrint attribute' old.fth
grep -q 'u#> u# u#s' old.fth
grep -q 'is counter' old.fth
toke -o old.fc old.fth >> words.log
cmp words.fc old.fc
