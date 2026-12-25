\  The FCode header crosses the end of the initial, 128K output buffer:
\  its format byte is written after the buffer has been relocated.

hex

tokenizer[
   ffff pci-data-structure-start
   ffff pci-data-structure-length
   34 pci-architecture
   1234 5678 020000 pci-header
]tokenizer

fcode-version2
fcode-end

pci-header-end
