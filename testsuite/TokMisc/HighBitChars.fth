\  Characters with the high bit set (here: Latin-1 e-acute, 0xE9)
\      must be tokenized as unsigned bytes, not sign-extended.

fcode-version2
hex
headers

: high-bit-chars  ( -- )
   ascii é  [char] é  control é
   ." café "
;

fcode-end
