\  Numbers that do not fit into the 32 bits of an FCode literal

fcode-version2

hex
ffffffff
-80000000
0000.0000.ffff.ffff
100000000
-80000001
123456789abcdef012345678
d# 4294967295
d# 4294967296

\  A number on the data stack is not written:  no warning
tokenizer[ 100000000 0= [if] [then] ]tokenizer

" "(12)\100000000000000000000"

fcode-end
