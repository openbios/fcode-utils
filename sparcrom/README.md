# sparcrom

Use the same commands for OpenBoot 2.x PROMs and OpenBoot 3.x or 4.x
firmware images containing OBMD modules. The reader detects the format
and decompresses Sun LZW streams automatically.

    sparcrom sparcstation-ipc_2.9.bin             # list a compressed ROM
    sparcrom -d parts ultra-60.bin                # extract kernels and programs
    dump-sparc-rom -v -d out sun-blade.bin       # also decompile and verify

For a Solaris firmware update, supply the extracted OBMD region or PROM
image. ZIP archives, Solaris update executables and system firmware
packages need to be unpacked first. The input and each expanded stream
can be up to 16 MiB.

## FCode and the Forth dictionary

Each `.fc` file is a program with a valid Sun or IEEE checksum, including
any padding in its declared length. One program can install several devices.
For example, `espdma` may also contain disk, tape and Ethernet drivers.

[dump-sparc-rom](../scripts/README.md) saves the listing as `layout.txt`
and passes each program to detok. It writes a `.DeTok` listing and a
`.fth` source file, then checks that toke reproduces the program exactly.

The kernel contains compiled Forth and native code. Its `.words` file
indexes linked dictionary headers. Its `.fcodes` file gives the FCode
numbers and names found through the interpreter's dispatch tables.
Execution tokens refer to compiled words and have their own numbering.
Private or unlinked words may have no recoverable name.

## OpenBoot 2.x

The reader reports the PROM vector, release, build date when available,
kernel and FCode table offsets. The kernel uses 16-bit execution tokens
in units of 4 or 16 bytes. `kernel.bin` contains the kernel through the end
of the image. The other parts are named `OFFSET-name.fc` and `OFFSET.bin`.

Concatenating the parts in listing order reproduces the scanned image.
For compressed PROMs such as the SS1 and IPC this is the expanded stream.
For a plain ROM, check the split with the following command.

    (cd out && awk '$1 ~ /^0x/ {print $3}' layout.txt |
        while read -r part; do cat "$part"; done) | cmp - ss5.bin

A dump with three identical 8 KiB pages in every 32 KiB region loses
dictionary data. The reader warns about this pattern, omits the name
files and returns status 2.

## OpenBoot 3.x and 4.x

`modules.tsv` records OBMD offsets, names and stored payload sizes,
including nested modules. `compression.tsv` records stream starts,
exclusive ends and expanded sizes. The listing gives the input offset
of each program or compressed stream and the extracted length.
Compressed program filenames end in `-0000.fc` for offset zero in the
expanded stream. The extracted files can overlap in the input and
cannot be concatenated to rebuild a flash image.

Each kernel has its own offset-prefixed files. Dictionary links are
32-bit byte offsets into that kernel. `private.fcodes` collects private
names shared by the kernel banks and names installed by the diagnostic
library. The dump script passes this file to detok for ordinary drivers.
The separate sequencer uses its own vocabulary, so its unresolved
tokens remain numeric. Some firmware has a kernel with no separate
FCode programs.
