\  detok -M:  the tokens of older versions of Apple's Open Firmware.  The
\  same FCode is decoded for each version.  toke does not write these
\  tokens, so they are given by their number.

fcode-version2
tokenizer[ hex
400 emit-fcode  402 emit-fcode  403 emit-fcode  404 emit-fcode
405 emit-fcode  406 emit-fcode  407 emit-fcode  408 emit-fcode
409 emit-fcode  40a emit-fcode  40b emit-fcode  40c emit-fcode
40d emit-fcode  40e emit-fcode  40f emit-fcode  410 emit-fcode
411 emit-fcode  412 emit-fcode  413 emit-fcode  414 emit-fcode
415 emit-fcode  416 emit-fcode  417 emit-fcode  418 emit-fcode
419 emit-fcode  41a emit-fcode  41b emit-fcode  41c emit-fcode
41d emit-fcode  41e emit-fcode  41f emit-fcode  420 emit-fcode
421 emit-fcode  422 emit-fcode  423 emit-fcode  424 emit-fcode
425 emit-fcode  426 emit-fcode  427 emit-fcode  428 emit-fcode
429 emit-fcode  42a emit-fcode  42b emit-fcode  42c emit-fcode
42d emit-fcode  42e emit-fcode  42f emit-fcode  430 emit-fcode
431 emit-fcode  432 emit-fcode  433 emit-fcode  434 emit-fcode
435 emit-fcode  436 emit-fcode  437 emit-fcode  438 emit-fcode
439 emit-fcode  43a emit-fcode  43b emit-fcode  43c emit-fcode
43d emit-fcode  43e emit-fcode  43f emit-fcode  440 emit-fcode
441 emit-fcode  442 emit-fcode  443 emit-fcode  444 emit-fcode
445 emit-fcode  446 emit-fcode  447 emit-fcode  448 emit-fcode
449 emit-fcode  44a emit-fcode  44b emit-fcode  44c emit-fcode
44d emit-fcode  44e emit-fcode  44f emit-fcode  450 emit-fcode
451 emit-fcode  452 emit-fcode  453 emit-fcode  454 emit-fcode
455 emit-fcode  456 emit-fcode  457 emit-fcode  458 emit-fcode
459 emit-fcode  45a emit-fcode  45b emit-fcode  45c emit-fcode
45d emit-fcode  45e emit-fcode  45f emit-fcode  460 emit-fcode
461 emit-fcode  462 emit-fcode

\  b(pushlocals) with a count of 2, and dup;  or b(allot) and x!
401 emit-fcode  2 emit-byte  47 emit-byte

\  Long branches, or tokens and  execute +
3fe emit-fcode  1d emit-byte  1e emit-byte
3ff emit-fcode  1d emit-byte  1e emit-byte
55d emit-fcode  1d emit-byte  1e emit-byte
55e emit-fcode  1d emit-byte  1e emit-byte

\  Not  code,s  and a 16-bit number
f8 emit-byte  f4 emit-byte  47 emit-byte  47 emit-byte

\  A complete long branch forward;  where 0x3fe is another token, the
\  first byte of the offset ends the FCode
3fe emit-fcode  0 emit-byte  5 emit-byte  47 emit-byte  47 emit-byte  47 emit-byte  b2 emit-byte
]tokenizer
fcode-end
