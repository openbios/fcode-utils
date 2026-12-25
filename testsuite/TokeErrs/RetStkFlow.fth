\  Return-Stack usage around Flow-Control constructs

[flag] Lower-Case-Token-Names

fcode-version2
headers

\  These are correct, and must not get a message.
: ok1 ( a -- ) >r begin dup if r> 2drop true exit then dup until r> drop false ;
: ok2 >r if r> else r> 1+ then ;
: ok3 >r case 1 of r> endof 2 of r> 1+ endof r> swap endcase ;
: ok4 >r begin r@ while r> 1- >r repeat r> drop ;
: ok5 >r 3 0 do i 2 = if unloop r> drop exit then loop r> ;
: ok6 3 0 do i >r r@ . r> 1 = if leave then loop ;
: ok7 >r begin dup again ;
: ok8 >r begin dup while dup while repeat then r> ;
: ok9 >r if r> exit else r@ . then r> ;
: ok10 >r 2 0 do 2 0 do i j + 1 = if unloop unloop r> exit then loop loop r> ;
: ok11 >r dup if r> drop exit then dup if r> exit then r> ;

\  Each of these has a mistake.
: bad1 >r if r> . then ;
: bad2 begin >r dup until ;
: bad3 >r 3 0 do r@ . loop r> drop ;
: bad4 3 0 do i >r loop ;
: bad5 3 0 do >r i . r> loop ;
: bad6 >r if exit then r> ;
: bad7 case 1 of >r endof 2 of drop endof endcase ;
: bad8 >r 3 0 do i if unloop exit then loop r> ;
: bad9 begin r> drop 0 until ;
: bad10 >r ;
: bad11 3 0 do >r leave loop ;
: bad12 if >r else drop then r> ;

fcode-end
