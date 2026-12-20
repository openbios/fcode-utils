\  detok -m reads the FCode of Apple's Open Firmware.  toke cannot
\  write these forms, so they are given as bytes.

fcode-version1
tokenizer[
\  1 constant /c  as token 0x5a:  the program redefines a standard token
a6 emit-byte  ca emit-byte  2 emit-byte  2f emit-byte  63 emit-byte
5a emit-byte  ba emit-byte

\  : kword  4 dup  lb?branch  1 +  ;  as token 0x1234.  f4 comes before
\  a 16-bit FCode number:  0x10ab is a token of the Forth kernel.  The
\  offset of the long branch has 16 bits, after fcode-version1 too.
b6 emit-byte  5 emit-byte  6b emit-byte  77 emit-byte  6f emit-byte
72 emit-byte  64 emit-byte  f4 emit-byte  12 emit-byte  34 emit-byte
b7 emit-byte  f4 emit-byte  10 emit-byte  ab emit-byte  47 emit-byte
3 emit-byte  fe emit-byte  0 emit-byte  4 emit-byte
a6 emit-byte  1e emit-byte  c2 emit-byte

\  code m.check!  mflr r0  blr  as token 0x1235:  code,s takes a 32-bit
\  length and the machine code
b6 emit-byte  8 emit-byte  6d emit-byte  2e emit-byte  63 emit-byte
68 emit-byte  65 emit-byte  63 emit-byte  6b emit-byte  21 emit-byte
f4 emit-byte  12 emit-byte  35 emit-byte  bf emit-byte  f8 emit-byte
0 emit-byte  0 emit-byte  0 emit-byte  8 emit-byte
7c emit-byte  8 emit-byte  2 emit-byte  a6 emit-byte
4e emit-byte  80 emit-byte  0 emit-byte  20 emit-byte

\  : spin  kword  lbbranch back to kword  ;  as token 0x1236
b6 emit-byte  4 emit-byte  73 emit-byte  70 emit-byte  69 emit-byte
6e emit-byte  f4 emit-byte  12 emit-byte  36 emit-byte  b7 emit-byte
f4 emit-byte  12 emit-byte  34 emit-byte
3 emit-byte  ff emit-byte  ff emit-byte  fb emit-byte  c2 emit-byte
]tokenizer
fcode-end
