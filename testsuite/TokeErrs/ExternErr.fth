\  Errors in  extern[ ... ]extern  and  import

]extern
extern[  : no-number ;  ]extern

fcode-version2
extern[
   tokenizer[ 803 next-fcode ]tokenizer
   : known ;
   extern[
   new-device
   import nested
   fcode-reset
   tokenizer[ 5 next-fcode ]tokenizer
   : unfinished
]extern
;

\  no-number  got 0x800,  known  and  unfinished  0x803 and 0x804
: a ;  : b ;  : c ;  : d ;  : e ;

: inside  extern[ ;
: inside-too  import some-word ;
import
1 if  extern[  then
extern[  1 if  ]extern
extern[
fcode-end

fcode-version2
extern[
