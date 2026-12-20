\  toke with the Mac-FCode flag writes the FCode of Apple's Open
\  Firmware.  TokMac.scr shows it with detok -m.

[flag] Mac-FCode
fcode-version1

\  Names for tokens of the Forth kernel.  They are found after all other
\  words:  true  stays the standard token.
tokenizer[
   10ab fcode-name 4
   1207 fcode-name true
]tokenizer

\  FCode numbers from 0x1000 up are written as f4 and 16 bits
tokenizer[ 1200 next-fcode ]tokenizer
: double  ( n -- 2n )  dup 4 drop + ;
tokenizer[ 1234 emit-fcode ]tokenizer
: tick-it  ['] 4 ;

\  Locals:  0x409 takes two from the stack, c is local 2
: swapper  { a b | c }  b a -> c  c a b ;
: no-locals  { }  ;

\  Machine code, after b(code) or anywhere
code m.check!
   7c0802a6   \  mflr r0
   4e800020   \  blr
end-code
create table
code,s  12345678 9abcdef0  end-code

\  Outside of a definition, if else then have long branches
true if  h# 1 drop  else  h# 2 drop  then
true if  true if  h# 3 drop  then  then
\  and definitions inside them, as in Apple's FCode
true if  new-device  0 value in-if  finish-device  then
\  but not inside a do loop
4 0 do  i if  h# 5 drop  then  loop

\  8-bit offsets that do not fit:  the largest in their direction
: far  ( flag -- )
   if  h# 1 drop  h# 2 drop  h# 3 drop  h# 4 drop  h# 5 drop  h# 6 drop  h# 7 drop  h# 8 drop  h# 9 drop  h# a drop  h# b drop  h# c drop  h# d drop  h# e drop  h# f drop  h# 10 drop  h# 11 drop  h# 12 drop  h# 13 drop  h# 14 drop  h# 15 drop  h# 16 drop  h# 17 drop  h# 18 drop  h# 19 drop  h# 1a drop  h# 1b drop  h# 1c drop  h# 1d drop  h# 1e drop  then
   begin  h# 1 drop  h# 2 drop  h# 3 drop  h# 4 drop  h# 5 drop  h# 6 drop  h# 7 drop  h# 8 drop  h# 9 drop  h# a drop  h# b drop  h# c drop  h# d drop  h# e drop  h# f drop  h# 10 drop  h# 11 drop  h# 12 drop  h# 13 drop  h# 14 drop  h# 15 drop  h# 16 drop  h# 17 drop  h# 18 drop  h# 19 drop  h# 1a drop  h# 1b drop  h# 1c drop  h# 1d drop  h# 1e drop  again
;

\  Apple's Open Firmware defines standard FCodes
tokenizer[ 44 next-fcode ]tokenizer
: within-it  ;
fcode-end
