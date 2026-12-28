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



def fcode_program():
    """FCode program: : hi ." hi" ; with an FCode header (start1)."""
    body = (bytes([0xb5, 0x08, 0x00])          # new-token 0x800
            + bytes([0xb7])                    # b(:)
            + bytes([0x12, 2]) + b'hi'         # b(") "hi"
            + bytes([0x90, 0xc2])              # type b(;)
            + bytes([0x00]))                   # end0
    return (bytes([0xf1, 0x08])
            + struct.pack('>HI', sum(body) & 0xffff, 8 + len(body))
            + body)


def fcode_image(fcode_at=None, last=False):
    """Open Firmware image, code type 1.  The PCI Bus Binding puts a
    pointer to the FCode program at offset 2; if fcode_at is None the
    pointer is 0 and the FCode program follows the PCI data structure."""
    header = (b'\x55\xaa' + struct.pack('<H', fcode_at or 0)
              + bytes(0x14) + struct.pack('<HH', 0x1c, 0))
    image = header + pci_data(0x01, last)
    if fcode_at is not None:
        image += bytes(fcode_at - len(image))
    image += fcode_program()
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

# Open Firmware images: one with the FCode program at the offset given by
# the pointer at offset 2, and one with a zero pointer and the FCode
# program right after the PCI data structure.
with open('OpenFirmware.rom', 'wb') as f:
    f.write(fcode_image(fcode_at=0x80) + fcode_image(last=True))

# Broken images, which romheaders must reject with a non-zero exit status:

# A file shorter than a ROM header
with open('Truncated.rom', 'wb') as f:
    f.write(x86_image()[:16])

# A ROM header without the 0x55aa signature
with open('BadSignature.rom', 'wb') as f:
    f.write(b'\x55\x55' + x86_image(last=True)[2:])

# A pointer to the PCI data structure past the end of the file
with open('BadDataPointer.rom', 'wb') as f:
    image = bytearray(x86_image(last=True))
    image[0x18:0x1a] = struct.pack('<H', 0x1f0)
    f.write(image)

# An image length of 0 in an image that is not the last one
with open('ZeroLength.rom', 'wb') as f:
    image = bytearray(x86_image())
    image[0x1c + 0x10:0x1c + 0x12] = struct.pack('<H', 0)
    f.write(image + x86_image(last=True))

# Broken images for detok, which must neither read past the end of the
# file nor loop:

# A ROM signature in a file shorter than a ROM header
with open('DtkShortHeader.rom', 'wb') as f:
    f.write(fcode_image(last=True)[:0x10])

# A pointer to the PCI data structure past the end of the file
with open('DtkBadDataPointer.rom', 'wb') as f:
    image = bytearray(fcode_image(last=True))
    image[0x18:0x1a] = struct.pack('<H', 0x1f0)
    f.write(image)

# An image length of 0 in an image that is not the last one
with open('DtkZeroLength.rom', 'wb') as f:
    image = bytearray(fcode_image())
    image[0x1c + 0x10:0x1c + 0x12] = struct.pack('<H', 0)
    f.write(image + fcode_image(last=True))

# An FCode header with a length of less than the 8 bytes of the header
with open('DtkShortFCodeLength.rom', 'wb') as f:
    image = bytearray(fcode_image(last=True))
    image[0x34 + 4:0x34 + 8] = struct.pack('>I', 4)
    f.write(image)

# An FCode header with a length of 2 GB or more
with open('DtkHugeFCodeLength.rom', 'wb') as f:
    image = bytearray(fcode_image(last=True))
    image[0x34 + 4:0x34 + 8] = struct.pack('>I', 0x80000013)
    f.write(image)

# BIOS and UEFI images around one with FCode, which is padded with 0xff
with open('MixedImages.rom', 'wb') as f:
    fcode = fcode_image()
    end = len(fcode.rstrip(b'\0')) + 1
    f.write(x86_image() + fcode[:end] + b'\xff' * (len(fcode) - end) +
            efi_image(11, 0x8664, last=True))

# FCode in an image with the wrong Code Type
with open('DtkWrongCodeType.rom', 'wb') as f:
    image = bytearray(fcode_image(last=True))
    image[0x1c + 0x14] = 0
    f.write(image)

# Files whose end does not match the end of the last image, which
# romheaders reports without failing:

# A ROM padded with 0xff to a flash chip size
with open('Padded.rom', 'wb') as f:
    f.write(x86_image(last=True) + b'\xff' * 1536)

# A ROM padded with zeros
with open('PaddedZero.rom', 'wb') as f:
    f.write(ipxe_image(last=True) + bytes(512))

# Bytes other than padding after the last image
with open('ExtraBytes.rom', 'wb') as f:
    f.write(efi_image(11, 0x8664, last=True) + b'\xff' * 14 + b'extra')

# A last image cut short of its Image Length
with open('TrimmedLast.rom', 'wb') as f:
    f.write(x86_image() + ipxe_image(last=True)[:0x100])

# Images that end with the file, but none has the last-image flag
with open('NoLastFlag.rom', 'wb') as f:
    f.write(x86_image() + ipxe_image())

# A PCI data structure at an odd address, with a value in the reserved field
with open('OddDataPointer.rom', 'wb') as f:
    image = bytearray(x86_image(last=True))
    image[0x1c:0x34] = b'\0' + image[0x1c:0x32] + b'\x34\x12'
    image[0x18:0x1a] = struct.pack('<H', 0x1d)
    f.write(image[:512])
