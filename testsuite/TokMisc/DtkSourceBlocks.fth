\  detok -s:  toke forgets the names defined in an FCode block at its
\  fcode-end, but goes on with the token numbers.  A later block that
\  uses a token of an earlier one must use its number.

hex
fcode-version2
headers
: first  1 ;
fcode-end

fcode-version2
: second  tokenizer[ 800 emit-fcode ]tokenizer ;
fcode-end
