\  FCodes assigned by Open Firmware Working Group recommended practices
\  after IEEE 1275-1994:
\      push-package  0x129, pop-package  0x12A   (Proposal 215)
\      foreground-color  0x168, background-color  0x169
\          (16-color Text Extension, Proposal 237)

fcode-version2

: with-package ( phandle -- )  push-package  pop-package ;
: colors ( -- fg bg )  foreground-color background-color ;
: set-colors ( fg bg -- )  to background-color  to foreground-color ;

fcode-end
