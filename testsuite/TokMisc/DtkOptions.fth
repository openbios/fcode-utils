\  detok options  -t  (indent with tabs) and  -i  (decode past the
\  FCode length).  Three tokens follow the FCode block:  1  2  end0 .

fcode-version2
headers
   : nested  0 if  1 if  2  then  then  ;
fcode-end

tokenizer[ a6 emit-byte a7 emit-byte 0 emit-byte ]tokenizer
