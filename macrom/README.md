# macrom

macrom lists and unpacks the Open Firmware in the boot ROM of a PowerPC Mac.
It reads the layout of the 2005 Mac mini G4, and that of the 4 MB ROMs of older
Power Macs, with versions 1.0.5 to 2.4 of Open Firmware.

    macrom boot.rom            # list the contents
    macrom -d out boot.rom     # unpack them into out/

The listing shows the Forth kernel, the FCode program that builds Open Firmware,
and the drivers and other items, with the PCI IDs or class codes they are for.
For the Mac mini it also has the loader blocks, with their build date, and their
entries. `-d` writes:

| File | Contents |
| --- | --- |
| `entryN.bin` | each entry of the first loader block, decompressed (Mac mini) |
| `kernel.bin` | the Forth kernel |
| `kernel.fcodes` | the FCodes the kernel names, as a list for `detok -f` |
| `openfirmware.fc` | the FCode program that builds Open Firmware |
| `NN-name.fc` | the FCode program of each item |
| `NN-name.bin` | an item that is not an FCode program |

To decode all the FCode as well, use [`dump-mac-rom`](../scripts/README.md),
which runs macrom and [detok](../detok/README.md). See `man macrom` for the
details.
