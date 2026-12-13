# Prekernel x86_64 linking

The prekernel is linked as a static PIE executable. The location pointer is set to 1 MiB for bootloaders which require it.

The prekernel link exports the following symbols:

| symbol                | description                                             |
| --------------------- | ------------------------------------------------------- |
| __prekernel_start     | the base address of the prekernel                       |
| __prekernel_end       | the end address of the prekernel                        |
| __prekernel_link_base | symbol pointing to a location holding __prekernel_start |
| __rela_dyn_start      | the start of the relocations section                    |
| __rela_dyn_end        | the end of the relocations section                      |
| __kernel_blob_start   | the start of the embedded kernel ELF                     |
| __kernel_blob_end     | the end of the embedded kernel ELF                      |
| __bss_start           | the start of the bss section                            |
| __bss_end             | the end of the bss section                              |

## Special prekernel link sections

| symbol       | description                                                                                                                                 |
| ------------ | ------------------------------------------------------------------------------------------------------------------------------------------- |
| .kernel_blob | contains the embedded kernel ELF                                                                                                            |
| .early_bss   | contains the boot stack and early page tables. While this section is named `bss`, it does not guarantee that the memory inside it is zeroed |

Additionally, `.rela.*` sections are loaded as progbits, since _certain_ bootloaders refuse to load binaries containing relocation sections.
