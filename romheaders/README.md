# romheaders

romheaders prints the headers of each image in a PCI option ROM, and extracts
FCode programs.

    $ romheaders card.rom

    Image 1:
    PCI Expansion ROM Header:
      Signature: 0x55aa (Ok)
      CPU unique data: 0x34 0x00 0x00 0x00 0x00 0x00 0x00 0x00
                       0x00 0x00 0x00 0x00 0x00 0x00 0x00 0x00
      Pointer to PCI Data Structure: 0x001c

    PCI Data Structure:
      Signature: 0x50434952 'PCIR' (Ok)
      Vendor ID: 0x1234
      Device ID: 0x5678
      Vital Product Data:  0x0000
      PCI Data Structure Length: 0x0018 (24 bytes)
      PCI Data Structure Revision: 0x00
      Class Code: 0x020000 (Ethernet controller)
      Image Length: 0x0001 blocks (512 bytes)
      Revision Level of Code/Data: 0x0002
      Code Type: 0x01 (Open Firmware)
      Last-Image Flag: 0x80 (last image in ROM)
      Reserved: 0x0000

    Platform specific data for Open Firmware compliant ROM:
      Pointer to FCode program: 0x0034

It also reports data after the last image, a last image that is longer than the
file, and a ROM in which no image is marked as the last.

To extract the FCode of the first Open Firmware image, or of image 2:

    romheaders -x card.rom > driver.fc
    romheaders -x -i 2 card.rom > driver.fc

`-X` instead of `-x` keeps the PCI headers in front of the FCode. Neither
copies the padding after it.

To split a ROM into its images and decompile them, use
[`dump-pci-rom`](../scripts/README.md). See `man romheaders` for the details.
