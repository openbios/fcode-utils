\  detok -r:  the report of the tokens an FCode block defines and uses

hex
fcode-version2

headerless
: first  1 2 + drop ;
headers
: second  first first ;
external
: third  second ;

\  Define a token in the range of the Standard, one twice, and leave
\  a gap.  toke does not allow that, so write them byte by byte:
\     named-token my-2dup 53  b(:) over over b(;)
\     new-token 08 01  b(:) b(;)
\     new-token 08 05  b(:) b(;)
tokenizer[
   b6 emit-byte 7 emit-byte
   6d emit-byte 79 emit-byte 2d emit-byte 32 emit-byte
   64 emit-byte 75 emit-byte 70 emit-byte
   53 emit-byte b7 emit-byte 48 emit-byte 48 emit-byte c2 emit-byte
   b5 emit-byte 8 emit-byte 1 emit-byte b7 emit-byte c2 emit-byte
   b5 emit-byte 8 emit-byte 5 emit-byte b7 emit-byte c2 emit-byte
]tokenizer

\  Use a historical, a vendor-unique, an unassigned and an undefined token
tokenizer[ 0b3 emit-fcode 601 emit-fcode 5f0 emit-fcode 804 emit-fcode ]tokenizer

fcode-end
