# fcode-utils

Tools for FCode, the byte code of Open Firmware (IEEE 1275-1994), in which
expansion cards for Sun, Apple and IBM machines carry their boot-time drivers:
a tokenizer, a detokenizer that can also decompile to Forth source, and tools
for PCI option ROMs and the boot ROMs of PowerPC Macs and Sun SPARC systems.

| Program | What it does |
| --- | --- |
| [`toke`](toke/README.md) | Translates Forth source into FCode, with a PCI ROM header if you want one |
| [`detok`](detok/README.md) | Decodes FCode into a listing or into Forth source |
| [`romheaders`](romheaders/README.md) | Prints the headers in a PCI option ROM and extracts its FCode |
| [`dump-pci-rom`](scripts/README.md) | Splits a PCI option ROM into its images and decompiles them |
| [`macrom`](macrom/README.md) | Lists and unpacks the Open Firmware in the boot ROM of a PowerPC Mac |
| [`dump-mac-rom`](scripts/README.md) | Does the same and decodes every FCode program it finds |
| [`sparcrom`](sparcrom/README.md) | Splits Sun OpenBoot 2.x, 3.x and 4.x images and indexes the Forth dictionary |
| [`dump-sparc-rom`](scripts/README.md) | Unpacks a Sun OpenBoot image, decompiles its FCode and checks the result with toke |

[`localvalues`](localvalues/README.md) has the Forth support code for named
parameters and local variables in FCode.

## Installing

    make
    sudo make install

This needs only a C compiler and GNU make, and installs into `/usr/local`.
`prefix`, `mandir` and `DESTDIR` work as usual, for example
`make prefix=$HOME/.local install`.

## Examples

`hello.fth`:

    fcode-version2
    headers
    : hello  ( -- )  " Hello, world!" type cr ;
    hello
    fcode-end

Tokenize it into `hello.fc`, and list the result:

    $ toke hello.fth
    $ detok hello.fc
    start1   ( 16-bit offsets)
      format:    0x08
      checksum:  0x0a22 (Ok)
      len:       0x0027 ( 39 bytes)
    named-token hello 0x800
    b(:) 
        b(") ( len=0xd [13 bytes] )
        " Hello, world!"
        type 
        cr 
    b(;) 
    hello 
    end0 
    \  Detokenization finished normally after 39 bytes.

List the images in an option ROM:

    $ dump-pci-rom -l card.rom
    image  offset     length     code type
    1      0x00000000 0x00000200 0x01 Open Firmware

Split it, and write headers, images, FCode, listings and Forth source to
`card.rom.dump`; or extract only the FCode:

    $ dump-pci-rom card.rom
    $ romheaders -x card.rom > driver.fc

## Documentation

Each program has a manual page. There are also longer guides, which are in
`documentation` as HTML files:

- [toke](https://openbios.github.io/fcode-utils/documentation/toke.html): what toke supports beyond the standard
- [detok](https://openbios.github.io/fcode-utils/documentation/detok.html): the output of detok
- [Local values](https://openbios.github.io/fcode-utils/documentation/localvalues.html): their syntax and implementation

`toke/examples` has some small programs, and the SCSI driver from the IEEE
1275 standard.

## Building in another directory, and testing

With `OBJDIR`, on every make command, nothing is written to the source tree:

    make OBJDIR=/tmp/fcode-build
    make OBJDIR=/tmp/fcode-build check

`make check` runs the test suite. If you change what a program prints, run
`make update-tests` and look at the differences before you commit them.
`testsuite/docker-test.sh linux/s390x` runs the tests on a big-endian machine
in Docker.

The C code is formatted with clang-format 23.1.8:

    git ls-files '*.c' '*.h' | xargs clang-format -i

## Help and bug reports

Open an issue at <https://github.com/openbios/fcode-utils/issues> or write to
the OpenBIOS mailing list, <openbios@openbios.org>. Please include the source or
ROM file that shows the problem, if you can.

## License

GNU General Public License, version 2; see [COPYING](COPYING). The files in
`localvalues` and parts of the documentation are under the Common Public
License 1.0 instead; they say so at the top.
