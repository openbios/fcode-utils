# dump-pci-rom, dump-mac-rom and dump-sparc-rom

These shell scripts take a whole ROM apart with the other programs. They use
the ones built in this source tree, or else those in the `PATH`.

## dump-pci-rom

    dump-pci-rom card.rom              # writes into card.rom.dump/
    dump-pci-rom -l card.rom           # only list the images
    dump-pci-rom -e 2 card.rom > 2.rom # extract image 2

| File | Contents |
| --- | --- |
| `headers.txt` | the headers of all images, from romheaders |
| `rom.fth` | Forth source for the whole ROM |
| `imageN.rom` | each image |
| `imageN.fc`, `imageN.DeTok`, `imageN.fth` | FCode, listing and Forth source of an Open Firmware image |
| `imageN.hex` | a hex dump of any other image |
| `trailer.bin` | data after the last image |

It checks that toke turns each `.fth` file back into the same bytes, so you can
edit the source and build a new ROM from it.

If you extract an image to use it by itself, add `-L`, which marks it as the
last one.

## dump-mac-rom

    dump-mac-rom boot.rom              # writes into boot.rom.dump/

This unpacks the boot ROM of a PowerPC Mac with [macrom](../macrom/README.md)
(see there for the ROMs it reads), puts its listing into `layout.txt`, and
writes a detok listing of each FCode program, ending in `.DeTok`. The names of
the FCodes come from the ROM itself and, for older ROMs, from detok.

## dump-sparc-rom

    dump-sparc-rom -d out ss5.bin

This uses [sparcrom](../sparcrom/README.md) to split an OpenBoot 2.x
PROM or a 3.x or 4.x OBMD image. It selects the FCode vocabulary
automatically, including private names recovered from the firmware.
It writes the listing to `layout.txt` and runs
`detok` on each extracted FCode program to produce a `.DeTok` listing
and `.fth` source. It checks that `toke` reproduces the original bytes
and saves tokenizer diagnostics in the corresponding `.log` file.
Use `-v` to include token numbers in the listings.

All three scripts have manual pages.
