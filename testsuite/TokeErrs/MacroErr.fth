\  Errors in macros show the name of the macro
fcode-version2
[macro] inner  dup no-such-word drop
[macro] outer  1 inner another-one
: x  inner ;
: y  outer ;
[macro] myself  1 myself
myself
[macro] ping  pong
[macro] pong  ping
ping
alias ping2 ping
ping2
no-macro
fcode-end
