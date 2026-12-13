# AMD64 System Call ABI

System calls on AMD64 are invoked only using the `syscall` instruction in 64 bit mode.

## Syscall register ABI

| register | purpose                        |
| -------- | ------------------------------ |
| `rax`    | syscall number/return register |
| `rdi`    | first argument register        |
| `rsi`    | second argument register       |
| `rdx`    | third argument register        |
| `r10`    | fourth argument register       |
| `r8`     | firth argument register        |
| `r9`     | sixth argument register        |
