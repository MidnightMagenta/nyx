# Prekernel Multiboot2 protocol

## Entry

The Multiboot2 protocol entry is implemented in `sys/prekernel/[arch]/multiboot2/head.S`.

### x86_64 entry

On an x86_64 processor a Multiboot2 compliant bootloader passes control to the loaded binary in 32-bit protected mode.
The entry code declares the Multiboot2 header with architecture i386, and declares a position-independent tag with the preference for the lowest address.
The entry code clears the interrupt flag, checks whether `eax` contains `MB2_BOOTLOADER_MAGIC`, calculates the current location of the binary by using the reserved field in the boot information header (this might need fixing in the future, if mb2 ever decides to use that field) by setting `esp` to that address, and executing the `call` instruction.
The obtained address is then used to calculate the address of the stack, which is moved to `esp`, the boot information structure pointer in `ebx` is moved to `esi`, and `prekernel_startup_32` is jumped to.

## proto helpers

The `arg` parameter contains the physical address of the Multiboot2 boot information structure.
