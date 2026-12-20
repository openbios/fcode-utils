\  detok -m shows the PowerPC instructions that code,s compiles, one
\  of each form.  The last two words are an AltiVec instruction and
\  one with a reserved field set, which are shown as  .long .

fcode-version1
tokenizer[
\  code ppc-forms  as token 0x1200,  then  code,s  and its length
b6 emit-byte  9 emit-byte  70 emit-byte  70 emit-byte  63 emit-byte
2d emit-byte  66 emit-byte  6f emit-byte  72 emit-byte  6d emit-byte
73 emit-byte  f4 emit-byte  12 emit-byte  0 emit-byte  bf emit-byte
f8 emit-byte  0 emit-byte  0 emit-byte  2 emit-byte  b4 emit-byte
38 emit-byte  60 emit-byte  ff emit-byte  fb emit-byte    \  li r3,-5
3c emit-byte  80 emit-byte  80 emit-byte  0 emit-byte    \  lis r4,0x8000
38 emit-byte  61 emit-byte  0 emit-byte  10 emit-byte    \  addi r3,r1,16
3c emit-byte  a5 emit-byte  12 emit-byte  34 emit-byte    \  addis r5,r5,0x1234
34 emit-byte  c6 emit-byte  ff emit-byte  ff emit-byte    \  addic. r6,r6,-1
20 emit-byte  e8 emit-byte  0 emit-byte  20 emit-byte    \  subfic r7,r8,32
1d emit-byte  2a emit-byte  0 emit-byte  c emit-byte    \  mulli r9,r10,12
7c emit-byte  3f emit-byte  b emit-byte  78 emit-byte    \  mr r31,r1
7c emit-byte  e7 emit-byte  3b emit-byte  79 emit-byte    \  mr. r7,r7
7c emit-byte  83 emit-byte  2b emit-byte  78 emit-byte    \  or r3,r4,r5
60 emit-byte  0 emit-byte  0 emit-byte  0 emit-byte    \  nop
60 emit-byte  63 emit-byte  80 emit-byte  0 emit-byte    \  ori r3,r3,0x8000
64 emit-byte  63 emit-byte  ff emit-byte  ff emit-byte    \  oris r3,r3,0xffff
68 emit-byte  84 emit-byte  0 emit-byte  1 emit-byte    \  xori r4,r4,1
6c emit-byte  84 emit-byte  0 emit-byte  2 emit-byte    \  xoris r4,r4,2
70 emit-byte  c5 emit-byte  0 emit-byte  ff emit-byte    \  andi. r5,r6,0xff
74 emit-byte  c5 emit-byte  80 emit-byte  0 emit-byte    \  andis. r5,r6,0x8000
7c emit-byte  83 emit-byte  28 emit-byte  38 emit-byte    \  and r3,r4,r5
7c emit-byte  83 emit-byte  28 emit-byte  79 emit-byte    \  andc. r3,r4,r5
7e emit-byte  b4 emit-byte  a8 emit-byte  f8 emit-byte    \  not r20,r21
7c emit-byte  83 emit-byte  28 emit-byte  f8 emit-byte    \  nor r3,r4,r5
7c emit-byte  83 emit-byte  2b emit-byte  b8 emit-byte    \  nand r3,r4,r5
7c emit-byte  83 emit-byte  2a emit-byte  38 emit-byte    \  eqv r3,r4,r5
7c emit-byte  83 emit-byte  2b emit-byte  38 emit-byte    \  orc r3,r4,r5
7c emit-byte  0 emit-byte  22 emit-byte  78 emit-byte    \  xor r0,r0,r4
7c emit-byte  83 emit-byte  28 emit-byte  30 emit-byte    \  slw r3,r4,r5
7c emit-byte  83 emit-byte  2c emit-byte  30 emit-byte    \  srw r3,r4,r5
7c emit-byte  83 emit-byte  2e emit-byte  31 emit-byte    \  sraw. r3,r4,r5
7c emit-byte  83 emit-byte  16 emit-byte  70 emit-byte    \  srawi r3,r4,2
54 emit-byte  83 emit-byte  40 emit-byte  2e emit-byte    \  slwi r3,r4,8
54 emit-byte  83 emit-byte  84 emit-byte  3e emit-byte    \  srwi r3,r4,16
54 emit-byte  83 emit-byte  4 emit-byte  3e emit-byte    \  clrlwi r3,r4,16
54 emit-byte  83 emit-byte  0 emit-byte  26 emit-byte    \  clrrwi r3,r4,12
54 emit-byte  83 emit-byte  20 emit-byte  3e emit-byte    \  rotlwi r3,r4,4
54 emit-byte  83 emit-byte  22 emit-byte  28 emit-byte    \  rlwinm r3,r4,4,8,20
50 emit-byte  22 emit-byte  d6 emit-byte  ba emit-byte    \  rlwimi r2,r1,26,26,29
5c emit-byte  83 emit-byte  28 emit-byte  3e emit-byte    \  rotlw r3,r4,r5
5c emit-byte  83 emit-byte  28 emit-byte  1e emit-byte    \  rlwnm r3,r4,r5,0,15
7c emit-byte  83 emit-byte  7 emit-byte  74 emit-byte    \  extsb r3,r4
7c emit-byte  83 emit-byte  7 emit-byte  35 emit-byte    \  extsh. r3,r4
7c emit-byte  83 emit-byte  0 emit-byte  34 emit-byte    \  cntlzw r3,r4
7c emit-byte  64 emit-byte  2a emit-byte  14 emit-byte    \  add r3,r4,r5
7c emit-byte  64 emit-byte  2e emit-byte  15 emit-byte    \  addo. r3,r4,r5
7c emit-byte  64 emit-byte  28 emit-byte  14 emit-byte    \  addc r3,r4,r5
7c emit-byte  64 emit-byte  29 emit-byte  14 emit-byte    \  adde r3,r4,r5
7c emit-byte  64 emit-byte  1 emit-byte  94 emit-byte    \  addze r3,r4
7c emit-byte  64 emit-byte  1 emit-byte  d4 emit-byte    \  addme r3,r4
7c emit-byte  64 emit-byte  28 emit-byte  50 emit-byte    \  subf r3,r4,r5
7c emit-byte  64 emit-byte  28 emit-byte  10 emit-byte    \  subfc r3,r4,r5
7c emit-byte  64 emit-byte  29 emit-byte  10 emit-byte    \  subfe r3,r4,r5
7c emit-byte  64 emit-byte  1 emit-byte  90 emit-byte    \  subfze r3,r4
7c emit-byte  64 emit-byte  0 emit-byte  d0 emit-byte    \  neg r3,r4
7c emit-byte  64 emit-byte  29 emit-byte  d6 emit-byte    \  mullw r3,r4,r5
7c emit-byte  64 emit-byte  28 emit-byte  96 emit-byte    \  mulhw r3,r4,r5
7c emit-byte  64 emit-byte  28 emit-byte  16 emit-byte    \  mulhwu r3,r4,r5
7c emit-byte  64 emit-byte  2b emit-byte  d6 emit-byte    \  divw r3,r4,r5
7c emit-byte  64 emit-byte  2b emit-byte  96 emit-byte    \  divwu r3,r4,r5
7c emit-byte  3 emit-byte  20 emit-byte  0 emit-byte    \  cmpw r3,r4
7c emit-byte  83 emit-byte  20 emit-byte  40 emit-byte    \  cmplw cr1,r3,r4
2f emit-byte  83 emit-byte  ff emit-byte  ff emit-byte    \  cmpwi cr7,r3,-1
28 emit-byte  3 emit-byte  10 emit-byte  0 emit-byte    \  cmplwi r3,4096
80 emit-byte  94 emit-byte  0 emit-byte  0 emit-byte    \  lwz r4,0(r20)
84 emit-byte  81 emit-byte  ff emit-byte  fc emit-byte    \  lwzu r4,-4(r1)
88 emit-byte  64 emit-byte  0 emit-byte  1 emit-byte    \  lbz r3,1(r4)
8c emit-byte  64 emit-byte  0 emit-byte  1 emit-byte    \  lbzu r3,1(r4)
a0 emit-byte  64 emit-byte  0 emit-byte  2 emit-byte    \  lhz r3,2(r4)
a8 emit-byte  64 emit-byte  0 emit-byte  2 emit-byte    \  lha r3,2(r4)
80 emit-byte  60 emit-byte  0 emit-byte  8 emit-byte    \  lwz r3,8(0)
90 emit-byte  14 emit-byte  0 emit-byte  c emit-byte    \  stw r0,12(r20)
94 emit-byte  21 emit-byte  ff emit-byte  f0 emit-byte    \  stwu r1,-16(r1)
98 emit-byte  64 emit-byte  0 emit-byte  0 emit-byte    \  stb r3,0(r4)
b0 emit-byte  64 emit-byte  0 emit-byte  2 emit-byte    \  sth r3,2(r4)
bb emit-byte  61 emit-byte  ff emit-byte  ec emit-byte    \  lmw r27,-20(r1)
bf emit-byte  61 emit-byte  ff emit-byte  ec emit-byte    \  stmw r27,-20(r1)
7c emit-byte  40 emit-byte  10 emit-byte  2e emit-byte    \  lwzx r2,0,r2
7c emit-byte  64 emit-byte  28 emit-byte  2e emit-byte    \  lwzx r3,r4,r5
7c emit-byte  64 emit-byte  28 emit-byte  ae emit-byte    \  lbzx r3,r4,r5
7c emit-byte  64 emit-byte  29 emit-byte  2e emit-byte    \  stwx r3,r4,r5
7c emit-byte  64 emit-byte  29 emit-byte  ee emit-byte    \  stbux r3,r4,r5
7c emit-byte  60 emit-byte  24 emit-byte  2c emit-byte    \  lwbrx r3,0,r4
7c emit-byte  64 emit-byte  2f emit-byte  2c emit-byte    \  sthbrx r3,r4,r5
7c emit-byte  60 emit-byte  20 emit-byte  28 emit-byte    \  lwarx r3,0,r4
7c emit-byte  60 emit-byte  21 emit-byte  2d emit-byte    \  stwcx. r3,0,r4
7c emit-byte  a4 emit-byte  44 emit-byte  aa emit-byte    \  lswi r5,r4,8
c0 emit-byte  23 emit-byte  0 emit-byte  4 emit-byte    \  lfs f1,4(r3)
c8 emit-byte  43 emit-byte  0 emit-byte  8 emit-byte    \  lfd f2,8(r3)
d8 emit-byte  41 emit-byte  ff emit-byte  f8 emit-byte    \  stfd f2,-8(r1)
7c emit-byte  23 emit-byte  24 emit-byte  2e emit-byte    \  lfsx f1,r3,r4
7c emit-byte  20 emit-byte  27 emit-byte  ae emit-byte    \  stfiwx f1,0,r4
fc emit-byte  22 emit-byte  18 emit-byte  2a emit-byte    \  fadd f1,f2,f3
ec emit-byte  22 emit-byte  18 emit-byte  28 emit-byte    \  fsubs f1,f2,f3
fc emit-byte  22 emit-byte  0 emit-byte  f2 emit-byte    \  fmul f1,f2,f3
ec emit-byte  22 emit-byte  18 emit-byte  24 emit-byte    \  fdivs f1,f2,f3
fc emit-byte  22 emit-byte  20 emit-byte  fa emit-byte    \  fmadd f1,f2,f3,f4
ec emit-byte  22 emit-byte  20 emit-byte  fc emit-byte    \  fnmsubs f1,f2,f3,f4
fc emit-byte  22 emit-byte  20 emit-byte  ee emit-byte    \  fsel f1,f2,f3,f4
fc emit-byte  1 emit-byte  10 emit-byte  0 emit-byte    \  fcmpu cr0,f1,f2
fc emit-byte  20 emit-byte  10 emit-byte  90 emit-byte    \  fmr f1,f2
fc emit-byte  20 emit-byte  10 emit-byte  50 emit-byte    \  fneg f1,f2
fc emit-byte  20 emit-byte  12 emit-byte  10 emit-byte    \  fabs f1,f2
fc emit-byte  20 emit-byte  10 emit-byte  18 emit-byte    \  frsp f1,f2
fc emit-byte  20 emit-byte  10 emit-byte  1e emit-byte    \  fctiwz f1,f2
fc emit-byte  0 emit-byte  4 emit-byte  8e emit-byte    \  mffs f0
fd emit-byte  fe emit-byte  5 emit-byte  8e emit-byte    \  mtfsf 0xff,f0
ff emit-byte  e0 emit-byte  0 emit-byte  4c emit-byte    \  mtfsb1 31
48 emit-byte  0 emit-byte  0 emit-byte  10 emit-byte    \  b .+0x10
4b emit-byte  ff emit-byte  ff emit-byte  e1 emit-byte    \  bl .-0x20
48 emit-byte  0 emit-byte  1 emit-byte  2 emit-byte    \  ba 0x100
4b emit-byte  f0 emit-byte  1 emit-byte  3 emit-byte    \  bla 0xfff00100
4e emit-byte  80 emit-byte  0 emit-byte  20 emit-byte    \  blr
4e emit-byte  80 emit-byte  0 emit-byte  21 emit-byte    \  blrl
4e emit-byte  80 emit-byte  4 emit-byte  20 emit-byte    \  bctr
4e emit-byte  80 emit-byte  4 emit-byte  21 emit-byte    \  bctrl
41 emit-byte  82 emit-byte  0 emit-byte  1c emit-byte    \  beq .+0x1c
40 emit-byte  86 emit-byte  ff emit-byte  f8 emit-byte    \  bne cr1,.-0x8
41 emit-byte  a0 emit-byte  ff emit-byte  f8 emit-byte    \  blt- .-0x8
40 emit-byte  a0 emit-byte  0 emit-byte  40 emit-byte    \  bge+ .+0x40
41 emit-byte  8b emit-byte  0 emit-byte  4 emit-byte    \  bso cr2,.+0x4
42 emit-byte  0 emit-byte  ff emit-byte  e8 emit-byte    \  bdnz .-0x18
42 emit-byte  40 emit-byte  0 emit-byte  8 emit-byte    \  bdz .+0x8
40 emit-byte  2 emit-byte  ff emit-byte  f8 emit-byte    \  bdnzf eq,.-0x8
4d emit-byte  82 emit-byte  0 emit-byte  20 emit-byte    \  beqlr
4c emit-byte  8a emit-byte  0 emit-byte  20 emit-byte    \  bnelr cr2
4c emit-byte  80 emit-byte  4 emit-byte  20 emit-byte    \  bgectr
42 emit-byte  80 emit-byte  0 emit-byte  0 emit-byte    \  bc 20,0,.+0x0
7c emit-byte  8 emit-byte  2 emit-byte  a6 emit-byte    \  mflr r0
7c emit-byte  8 emit-byte  3 emit-byte  a6 emit-byte    \  mtlr r0
7c emit-byte  69 emit-byte  3 emit-byte  a6 emit-byte    \  mtctr r3
7c emit-byte  69 emit-byte  2 emit-byte  a6 emit-byte    \  mfctr r3
7c emit-byte  61 emit-byte  2 emit-byte  a6 emit-byte    \  mfxer r3
7c emit-byte  70 emit-byte  fa emit-byte  a6 emit-byte    \  mfspr r3,1008
7c emit-byte  70 emit-byte  fb emit-byte  a6 emit-byte    \  mtspr 1008,r3
7c emit-byte  53 emit-byte  42 emit-byte  a6 emit-byte    \  mfsprg r2,3
7c emit-byte  10 emit-byte  43 emit-byte  a6 emit-byte    \  mtsprg 0,r0
7c emit-byte  7a emit-byte  2 emit-byte  a6 emit-byte    \  mfsrr0 r3
7c emit-byte  7b emit-byte  3 emit-byte  a6 emit-byte    \  mtsrr1 r3
7c emit-byte  7f emit-byte  42 emit-byte  a6 emit-byte    \  mfpvr r3
7c emit-byte  76 emit-byte  2 emit-byte  a6 emit-byte    \  mfdec r3
7c emit-byte  76 emit-byte  3 emit-byte  a6 emit-byte    \  mtdec r3
7c emit-byte  16 emit-byte  83 emit-byte  a6 emit-byte    \  mtibatu 3,r0
7c emit-byte  3d emit-byte  82 emit-byte  a6 emit-byte    \  mfdbatl r1,2
7c emit-byte  0 emit-byte  0 emit-byte  a6 emit-byte    \  mfmsr r0
7c emit-byte  0 emit-byte  1 emit-byte  24 emit-byte    \  mtmsr r0
7c emit-byte  6e emit-byte  4 emit-byte  a6 emit-byte    \  mfsr r3,14
7c emit-byte  60 emit-byte  21 emit-byte  e4 emit-byte    \  mtsrin r3,r4
7c emit-byte  6c emit-byte  42 emit-byte  e6 emit-byte    \  mftb r3
7c emit-byte  8d emit-byte  42 emit-byte  e6 emit-byte    \  mftbu r4
7c emit-byte  60 emit-byte  0 emit-byte  26 emit-byte    \  mfcr r3
7c emit-byte  68 emit-byte  1 emit-byte  20 emit-byte    \  mtcrf 0x80,r3
7c emit-byte  6f emit-byte  f1 emit-byte  20 emit-byte    \  mtcr r3
4c emit-byte  80 emit-byte  0 emit-byte  0 emit-byte    \  mcrf cr1,cr0
4c emit-byte  c6 emit-byte  31 emit-byte  82 emit-byte    \  crclr 6
4c emit-byte  c6 emit-byte  32 emit-byte  42 emit-byte    \  crset 6
4c emit-byte  12 emit-byte  93 emit-byte  82 emit-byte    \  crmove 0,18
4c emit-byte  22 emit-byte  10 emit-byte  42 emit-byte    \  crnot 1,2
4c emit-byte  22 emit-byte  1b emit-byte  82 emit-byte    \  cror 1,2,3
7c emit-byte  0 emit-byte  4 emit-byte  ac emit-byte    \  sync
4c emit-byte  0 emit-byte  1 emit-byte  2c emit-byte    \  isync
7c emit-byte  0 emit-byte  6 emit-byte  ac emit-byte    \  eieio
7c emit-byte  0 emit-byte  18 emit-byte  ac emit-byte    \  dcbf 0,r3
7c emit-byte  3 emit-byte  20 emit-byte  6c emit-byte    \  dcbst r3,r4
7c emit-byte  0 emit-byte  1f emit-byte  ec emit-byte    \  dcbz 0,r3
7c emit-byte  0 emit-byte  7 emit-byte  ac emit-byte    \  icbi 0,r0
7c emit-byte  0 emit-byte  1b emit-byte  ac emit-byte    \  dcbi 0,r3
7c emit-byte  0 emit-byte  1a emit-byte  64 emit-byte    \  tlbie r3
7c emit-byte  0 emit-byte  4 emit-byte  6c emit-byte    \  tlbsync
4c emit-byte  0 emit-byte  0 emit-byte  64 emit-byte    \  rfi
44 emit-byte  0 emit-byte  0 emit-byte  2 emit-byte    \  sc
7f emit-byte  e0 emit-byte  0 emit-byte  8 emit-byte    \  trap
7c emit-byte  83 emit-byte  20 emit-byte  8 emit-byte    \  tw 4,r3,r4
f emit-byte  e0 emit-byte  0 emit-byte  0 emit-byte    \  twi 31,r0,0
10 emit-byte  0 emit-byte  0 emit-byte  0 emit-byte    \  .long 0x10000000
7c emit-byte  0 emit-byte  0 emit-byte  2c emit-byte    \  .long 0x7c00002c
]tokenizer
fcode-end
