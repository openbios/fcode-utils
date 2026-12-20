\  fcode-checksum:  write a given checksum into the FCode header instead
\  of the sum, to rebuild FCode whose checksum does not match

hex
fcode-version2
tokenizer[ 1234 fcode-checksum ]tokenizer
headers
: hello  ." hello" cr ;
fcode-end

\  The next FCode block gets the sum again
fcode-version2
: second  1 ;
fcode-end
