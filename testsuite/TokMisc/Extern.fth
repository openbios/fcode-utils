\  extern[ ... ]extern  declares words without writing them, and  import
\  makes a  defer  word for a word that is looked up by its name.

\  Before the FCode header is fine, as nothing is written
extern[
   tokenizer[ 7f0 next-fcode ]tokenizer
   : vendor-word ;
]extern

fcode-version2
headers
: before  1 ;

\  Numbers below 0x800 are allowed.  The header flag, the size of the
\  offsets and the number of the next word are the same afterwards.
extern[
   tokenizer[ 5a0 next-fcode ]tokenizer
   external
   fload ExternWords.fth
]extern

: user  hello level drop scratch drop vendor-word ;
5 to level
['] user to hook

import dma-sync
instance import MixedCase
headerless
import no-header
: use-them  dma-sync MixedCase no-header ;
fcode-end

\  Words of the first block for the second one.  The names of the first
\  block are forgotten, and its numbers are not an overlap here.
fcode-version1
extern[
   tokenizer[ 801 next-fcode ]tokenizer
   : user ;
]extern
: again-user  user ;
\  The offsets have 8 bits
import short-offset
fcode-end
