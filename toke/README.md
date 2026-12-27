# toke

toke translates Forth source into FCode, the byte code of Open Firmware
(IEEE 1275-1994). It can also put the PCI header around it that an expansion
ROM needs.

    toke driver.fth                 # writes driver.fc
    toke -o driver.rom driver.fth   # writes driver.rom

It is silent unless there are warnings or errors, or the source prints a
message. After an error it writes no output and exits with status 1; `-i`
writes the output anyway. `-v` adds advisory messages and a summary.

## A PCI option ROM

    hex
    tokenizer[ 1234 5678 020000 ]tokenizer   \ vendor, device, class code
    pci-header
       tokenizer[ 2 ]tokenizer pci-revision
       fcode-version2
          " ethernet" device-name
       fcode-end
    pci-end

Words between `tokenizer[` and `]tokenizer` are executed by toke instead of
being compiled. `pci-end` sets the image length and pads the image to a
multiple of 512 bytes. A source file can hold several images; put
`not-last-image` before the `pci-end` of all but the last.

## Source files

- Numbers are decimal until `hex`. `h#` and `d#` set the base of one number.
- `fcode-version2` starts an FCode block with `start1`; `fcode-end` ends it and
  fills in length and checksum.
- `fload file.fth` includes a source file, `encode-file file.bin` compiles a
  file as a property value. With `-I dir`, only the given directories are
  searched, so add `-I.` if you still want the current one.
- FCode numbers for new words start at 0x800. `tokenizer[ h# 900 next-fcode ]tokenizer`
  continues at 0x900.

## Strings

Escape sequences in strings:

| Sequence | Result |
| --- | --- |
| `""` | a quote |
| `"n` or `"l` | a newline (0x0a) |
| `"r` | a carriage return |
| `"t` | a tab |
| `"f` | a form feed |
| `"b` | a backspace |
| `"!` | a bell |
| `"^x` | control-x, for any character x |
| `"(01 32 8e)` | the bytes 0x01, 0x32 and 0x8e |

`\n` and `\t` work as in C; `-f noC-Style-string-escape` turns that off.

`[fcode-date]` and `[fcode-time]` compile the date and time of the build as
strings. For reproducible output, set `SOURCE_DATE_EPOCH`.

## Conditionals

    [ifdef] DEBUG
       " debug build" type
    [else]
       " release build" type
    [then]

Define the symbol with `toke -d DEBUG driver.fth`.

## Local values

With `-f Local-Values`, a definition can name its parameters and, after a `|`,
uninitialized local variables:

    fcode-version2
    fload LocalValuesSupport.fth
    : volume  { width height | layers -- n }
       2 -> layers
       width height * layers *
    ;
    fcode-end

The support code is in `localvalues`:

    toke -f Local-Values -I. -I../localvalues volume.fth

It becomes part of the driver and adds about 200 bytes.

## Special cases

- `-f Sun-Style-Checksum` is for SPARC Enterprise machines such as the M3000,
  M4000 and M9000.
- `-f Mac-FCode` writes the FCode dialect in the boot ROMs of PowerPC Macs.

`toke -f help` lists all these flags and their defaults.

## More

`man toke` has all options. [toke.html](https://openbios.github.io/fcode-utils/documentation/toke.html) in
`documentation` is the full guide, with macros, conditionals, device nodes and
control over FCode numbers. `examples` has some small programs.
