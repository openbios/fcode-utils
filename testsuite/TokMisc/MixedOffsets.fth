\  OFFSET16 inside of control structures that were started with 8-bit offsets:
\  each forward branch keeps the size of offset that was reserved for it.

fcode-version1

if  offset16  then
if  then

fcode-end

fcode-version1

0 case
   1 of  2  offset16  endof
   3 of  4  endof
endcase

fcode-end

fcode-version1

begin  0 while  offset16  repeat

fcode-end
