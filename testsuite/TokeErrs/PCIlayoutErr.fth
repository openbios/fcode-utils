\  Errors in the PCI header layout directives

hex

tokenizer[
   pci-entry                        \  Before PCI-HEADER
   10 pci-data-structure-start      \  Too small
   10000 pci-data-structure-start   \  Too large
   10 pci-data-structure-length     \  Too small
   10000 set-vpd-offset             \  Too large
   10000 pci-architecture           \  Too large
   1234 5678 020000 pci-header
   20 pci-data-structure-start      \  After PCI-HEADER
   1c pci-data-structure-length     \  After PCI-HEADER
   pci-entry
   100 pci-architecture             \  With PCI-ENTRY
]tokenizer

fcode-version2
   : foo  b# 102 ;                  \  Not a binary number
fcode-end

pci-header-end

tokenizer[ 1234 5678 020000 ]tokenizer
pci-header                          \  Not allowed after PCI-HEADER:
fcode-version2                      \     PCI-ENTRY and then
fcode-end
tokenizer[ 100 pci-architecture pci-entry ]tokenizer
pci-header-end

tokenizer[ 10 rom-size ]tokenizer   \  Smaller than the output
