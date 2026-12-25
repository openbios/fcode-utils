\  Characters with the high bit set (Latin-1:  0xE9, 0xFF and 0x80) in numbers
\      made of characters must be taken as unsigned bytes:  the sign must not
\      spread into the bytes of the other characters.

fcode-version2
headers

: right-justified  ( -- n1 .. n6 )
   a# é
   a# Aé
   a# éA
   a# ÿABC
   a# AB€C
   a# AÿBCD
;

: left-justified  ( -- n1 .. n6 )
   al# é
   al# Aé
   al# éA
   al# ÿABC
   al# AB€C
   al# AÿBCD
;

fcode-end
