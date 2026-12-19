\  dump-pci-rom:  a plain FCode program, without a PCI ROM header.
\  DumpPciRom.scr also splits PCIlayout.fc, made by the PCIlayout test,
\  and ../RomHeaders/MultiImage.rom.

hex
fcode-version2
headers
: hello  ." hello" cr ;
fcode-end
