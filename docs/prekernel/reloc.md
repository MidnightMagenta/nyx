# Prekernel relocations

The prekernel is built as a static PIE. On startup it relocates itself to whatever address it was loaded at.

The relocations are applied using the method described in the System V ABI ELF section. All relocations MUST be of type PREKERNEL_ARCH_R_RELATIVE.

Before the call to `prekernel_relocate_self()`, global symbols may not be accessed directly, and `prekernel_relocate_self()` itself must also not access any global symbols.
