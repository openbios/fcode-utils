\  Loaded between  extern[  and  ]extern  by Extern.fth:  the source of
\  words that exist elsewhere.
: hello  ( -- )  0 if  ." hi" cr  then ;
0 value level
defer hook
20 buffer: scratch
