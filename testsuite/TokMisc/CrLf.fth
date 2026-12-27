\  A file with DOS line ends gives the same FCode as one without
fcode-version2
headers
: two-lines  " one
two" ;
: spaces  " one 
 two"n" ;
: value-word  ( a comment
   across lines )  h# 12 ;
[macro] mac  dup drop
: use-mac  mac ;
fcode-end
