\  detok -s:  Forth source that toke turns back into the same bytes

hex
fcode-version2

headers
: choose  if 1 else 2 then ;
: count-down  begin dup while 1- repeat drop ;
: two-whiles  begin dup while dup 5 < while 1- repeat then drop ;
: find-five  10 0 do i 5 = if leave then loop ;
: odd-ones  10 0 ?do i ?leave 2 +loop ;
: pick-one  case 1 of 10 endof 2 of 20 endof drop 0 endcase ;
: forever  begin 1 until begin again ;
: nested  10 0 do 5 0 do i j + drop loop loop ;
: early  10 0 do i 3 = if unloop exit then loop ;
: strings  " plain" type " with ""quotes""" type " "(00 ff)bytes" type ;
: numbers  d# 10 o# 17 b# 101 -1 0 ;
: self  dup if 1- recurse then ;

0 value v
: set-v  5 to v ;
defer dd
' choose to dd
create table  1 c, 2 w, 3 l, 4 ,
d# 100 buffer: buf
struct 4 field >one 8 field >two constant /pair
variable var
2 constant two
instance variable per-instance

headerless
: hidden  choose ;
external
: open  true ;

\  A token number out of order, and a gap
tokenizer[ 830 next-fcode ]tokenizer
: late  ;

new-device
   : inner  1 ;
   inner drop
finish-device

fcode-end
