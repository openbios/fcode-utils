# Local values

Forth code that an FCode program needs at run time to use named parameters and
local variables, which toke supports with `-f Local-Values`:

    fcode-version2
    fload LocalValuesSupport.fth
    : volume  { width height | layers -- n }
       2 -> layers
       width height * layers *
    ;
    fcode-end

Tokenize it with the path to this directory:

    toke -f Local-Values -I. -I/path/to/localvalues volume.fth

Load one of these files, before the first definition that uses local values:

| File | Use |
| --- | --- |
| `LocalValuesSupport.fth` | for one device node |
| `GlobalLocalValues.fth` | for all device nodes of the program |
| `GlobalLocalValuesDevel.fth` | the same, and measures how much storage is used |
| `TotalLocalValuesSupport.fth` | chooses with `-d Global-Locals` and `-d Locals-Release` |

Load `LocalValuesDevelSupport.fth` after `LocalValuesSupport.fth` to measure
the storage for one device node.

There is room for 64 local values at a time, counting those of nested calls.
For another size, define `_local-storage-size_` before loading the file, or
on the command line:

    toke -d '_local-storage-size_=d# 42' ...

During development, `max-local-storage-size` returns the most that a test run
has used. The development files redefine two words, so toke warns about
duplicate definitions. Take them out again for the final build.

[localvalues.html](https://openbios.github.io/fcode-utils/documentation/localvalues.html) in `documentation`
describes the syntax and the implementation. The files here are under the
Common Public License 1.0, not the GPL.
