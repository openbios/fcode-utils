#!/usr/bin/env python3
#
#  Generate the PCI option ROM images for the romheaders tests.
#
#  The images are synthetic: they have valid headers as described in the
#  PCI Firmware Specification and the UEFI Specification (section "PCI
#  Option ROMs"), and zeros everywhere else.  Run this script in this
#  directory to regenerate them.

import struct


def pci_data(code_type, last, vendor=0x8086, device=0x100e, blocks=1):
    """PCI Data Structure, revision 0 (PCI 2.2 layout, 0x18 bytes)."""
    return (b'PCIR'
            + struct.pack('<HHHHB', vendor, device, 0, 0x18, 0)
            + bytes([0x00, 0x00, 0x02])        # class code 0x020000 (Ethernet)
            + struct.pack('<HHBBH', blocks, 0x0001, code_type,
                          0x80 if last else 0x00, 0))


def x86_image(last=False):
    """Legacy x86 image, code type 0: size, then a short jump to the INIT code."""
    header = (b'\x55\xaa' + bytes([1])         # 1 block of 512 bytes
              + b'\xeb\x40'                    # jmp short +0x40
              + bytes(0x18 - 5)
              + struct.pack('<HH', 0x1c, 0))   # PCI data structure at 0x1c
    image = header + pci_data(0x00, last)
    return image + bytes(512 - len(image))


def efi_image(subsystem, machine, compressed=False, signature=0x0ef1,
              last=False):
    """EFI image, code type 3."""
    header = (b'\x55\xaa'
              + struct.pack('<HIHHH', 1, signature, subsystem, machine,
                            1 if compressed else 0)
              + bytes(8)                       # reserved
              + struct.pack('<HHH', 0x38, 0x1c, 0))
    image = header + pci_data(0x03, last)
    return image + bytes(512 - len(image))


def ipxe_image(last=False):
    """Image with code type 0xff, as used by iPXE."""
    header = b'\x55\xaa' + bytes(0x16) + struct.pack('<HH', 0x1c, 0)
    image = header + pci_data(0xff, last)
    return image + bytes(512 - len(image))


# x86-64 EFI boot service driver, the most common case
with open('EfiX64.rom', 'wb') as f:
    f.write(efi_image(11, 0x8664, last=True))

# A combined ROM: legacy x86, compressed AArch64 EFI runtime driver, an
# EFI image with unknown subsystem and machine type, an EFI image with an
# invalid EFI signature, and an iPXE image.
with open('MultiImage.rom', 'wb') as f:
    f.write(x86_image()
            + efi_image(12, 0xaa64, compressed=True)
            + efi_image(99, 0x1234)
            + efi_image(10, 0x8664, signature=0xdeadbeef)
            + ipxe_image(last=True))
