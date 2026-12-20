\  Errors in the Forth for Apple's Open Firmware

fcode-version1
\  code and code,s need the Mac-FCode flag
code no-flag  4e800020 end-code
[flag] Mac-FCode
\  Only 32-bit hexadecimal words are machine code
code bad-word  4e800020 blr 123456789  end-code
\  Apple's Open Firmware has eight Locals
: too-many  { l0 l1 l2 l3 l4 l5 l6 l7 l8 }  l0 ;
tokenizer[ 1000 fcode-name big ]tokenizer
: uses-big  big ;
\  Definitions are made inside long ifs only
4 0 do  : in-do ;  loop
\  FCode numbers start at 0x10
tokenizer[ f next-fcode ]tokenizer
\  The machine code ends with the file
code unended  4e800020
