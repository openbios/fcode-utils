\  FCode 0x122 is  memory-test-suite  (IEEE 1275-1994).  Earlier versions
\  of toke and detok called it  memory-test-issue ; toke still accepts
\  that name.  Both must produce the same FCode.
fcode-version2
: test-by-spec-name   ( addr len -- fail? )  memory-test-suite ;
: test-by-old-name    ( addr len -- fail? )  memory-test-issue ;
fcode-end
