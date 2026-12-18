\  File names are expanded without the Shell:  only  $NAME  and  ${NAME}
\      are replaced, and command substitution is not performed.
\  The test script checks that the file  ExpNoShell.ran  was not created.

fcode-version2

\  Must not run  touch
fload x$(touch${IFS}ExpNoShell.ran)y.fth
encode-file x`touch${IFS}ExpNoShell.ran`y.bin

\  An unset variable expands to nothing, so this finds OneBeer.fth
fload ${PWD}/../TokeCommon/${EXPNOSHELL_UNSET_VARIABLE}OneBeer.fth

\  A '$' that does not start a variable name is kept
fload $/NonExist.fth
fload ${}/NonExist.fth

fcode-end
