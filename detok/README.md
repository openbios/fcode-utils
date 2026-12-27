# detok

detok decodes FCode, the byte code of Open Firmware (IEEE 1275-1994). It prints
a listing, or Forth source that [toke](../toke/README.md) turns back into the
same bytes.

    detok driver.fc
    detok card.rom

In a PCI option ROM it also decodes the PCI headers, and skips images without
FCode, such as those for a BIOS or UEFI.

## Reading the listing

`-o` adds the offsets, `-v` the FCode numbers (and a copyright notice, not
shown here):

    $ detok -ov hello.fc
         0: start1 ( 0x0f1 )   ( 16-bit offsets)
         1:   format:    0x08
         2:   checksum:  0x0a22 (Ok)
         4:   len:       0x0027 ( 39 bytes)
         8: named-token ( 0x0b6 ) hello 0x800
        17: b(:) ( 0x0b7 ) 
        18:     b(") ( 0x012 ) ( len=0xd [13 bytes] )
                " Hello, world!"
        33:     type ( 0x090 ) 
        34:     cr ( 0x092 ) 
        35: b(;) ( 0x0c2 ) 
        36: hello ( 0x800 ) 
        38: end0 ( 0x000 ) 
    \  Detokenization finished normally after 39 bytes.

`named-token hello 0x800` assigns FCode 0x800 to the word `hello`, which
`b(:)` ... `b(;)` defines. Headerless words have no name in the FCode and
appear as `new-token` with only a number.

## Getting source

    $ detok -s hello.fc
    \  Forth source from detok -s;  toke turns it back into the same bytes
    start1
    headers
    : hello
       " Hello, world!" type cr
    ;
    hello
    fcode-end

Headerless words are named after their FCode number, as in `unnamed-801`.

For a ROM with several images, `dump-pci-rom card.rom` writes listing and
source of each into its own file, and checks that toke makes the same bytes
from the source.

## Unusual input

- `-a` continues after `end0`. `-i` ignores the length in the FCode header and
  decodes to the end of the image or file.
- `-r` reports which FCodes a program defines, which it uses, and which it uses
  without defining them.
- `-f list` names vendor-specific FCodes below 0x800. Each line of the list has
  a hexadecimal number and a name, such as `407 my-word`.
- `-2` prints the names of FCode 2.x where they differ from 3.x.
- `-m` reads the FCode in the boot ROMs of PowerPC Macs, and `-M version` that
  of older versions of Apple's Open Firmware.
  [`dump-mac-rom`](../scripts/README.md) unpacks the ROM of a Mac mini G4 and
  runs detok on its contents.

`man detok` has all options, and [detok.html](https://openbios.github.io/fcode-utils/documentation/detok.html) in
`documentation` describes the output in more detail.
