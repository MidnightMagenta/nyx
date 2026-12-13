/*
 * The prekernel is linked as a static PIE. The link address only matters to
 * loaders which ignore the fact that the image is relocatable.
 */
OUTPUT_FORMAT("elf64-x86-64")
ENTRY(prekernel_entry)

PHDRS {
    text        PT_LOAD FLAGS(5);           /* R_E */
    data        PT_LOAD FLAGS(6);           /* RW_ */
    dynamic     PT_DYNAMIC FLAGS(6);        /* RW_ */
}

SECTIONS {
    . = 1M;
    __prekernel_start = .;

    .text : {
        KEEP(*(.boot_header))
        *(.head.text)
        *(.text .text.*)
    } :text

    .rodata : {
        *(.rodata .rodata.*)
        /* link time address of the image, for the self relocation code */
        . = ALIGN(8);
        __prekernel_link_base = .;
        QUAD(__prekernel_start)

        /*
         * Dynamic relocations, applied by the prekernel itself. Kept inside
         * of .rodata, since GRUB refuses to load ELF files that contain
         * relocation sections.
         */
        __rela_dyn_start = .;
        *(.rela.*)
        __rela_dyn_end = .;
    } :text

    .dynsym     : { *(.dynsym) } :text
    .dynstr     : { *(.dynstr) } :text
    .hash       : { *(.hash) } :text
    .gnu.hash   : { *(.gnu.hash) } :text

    . = ALIGN(0x1000);

    .data.rel.ro : { *(.data.rel.ro .data.rel.ro.*) } :data
    .dynamic : { *(.dynamic) } :data :dynamic
    .got : { *(.got) *(.got.plt) } :data

    .data : {
        *(.data .data.*)
    } :data

    .kernel_blob ALIGN(0x1000) : {
        __kernel_blob_start = .;
        KEEP(*(.kernel_blob*))
        __kernel_blob_end = .;
    } :data

    .bss ALIGN(0x1000) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    } :data

    /* NOT CLEARED ON STARTUP, holds the boot stack and the early page tables */
    .early_bss ALIGN(0x1000) (NOLOAD) : {
        *(.early_bss)
    } :data

    . = ALIGN(0x1000);
    __prekernel_end = .;

    /DISCARD/ : {
        *(.interp)
        *(.note .note.*)
        *(.eh_frame .eh_frame_hdr)
        *(.comment)
    }
}
