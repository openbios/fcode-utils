\  PCI header layout directives, BINARY and B#

hex

\  First image:  the PCI Data Structure at 0x20, 0x1c bytes long,
\  Vital Product Data at 0x80, and four bytes between the PCI Data
\  Structure and the FCode.  Offset 2 points to the FCode header.
tokenizer[
   20 pci-data-structure-start
   1c pci-data-structure-length
   80 set-vpd-offset
   1234 5678 020000 pci-header
   de emit-byte ad emit-byte be emit-byte ef emit-byte
]tokenizer
not-last-image

fcode-version2
headers
   b# 1010 constant ten
   binary 1111 constant fifteen hex
   : to-binary  binary ;
fcode-end

pci-header-end

\  Second image:  default layout, and two FCode blocks.  PCI-ENTRY
\  makes offset 2 point to the second one.
tokenizer[ 1234 5678 020000 pci-header ]tokenizer
not-last-image

fcode-version2
headers
   : skipped  ;
fcode-end

tokenizer[ pci-entry ]tokenizer

fcode-version2
headers
   : second  b# 11 ;
fcode-end

pci-header-end

\  Third image:  an explicit value for offset 2.
tokenizer[
   ffe pci-architecture
   1234 5678 020000 pci-header
   last-image
]tokenizer

fcode-version2
   : third  ;
fcode-end

pci-header-end

\  Pad the ROM with 0xFF to 4K.
tokenizer[ 1000 rom-size ]tokenizer
