# Prekernel lib

The prekernel lib provides basic functionality for the prekernel to utilize. Available functions have the same semantics as their namesakes in the C standard library.

| function                                                     | description                                                                                                                            |
| ------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------- |
| `prekernel_memset(void *dest, int c, size_t len)`            | sets `len` bytes to `c` at `dest`                                                                                                      |
| `prekernel_memcpy(void *dest, const void *src, size_t len)`  | copies `len` bytes from `src` to `dest`                                                                                                |
| `prekernel_memmove(void *dest, const void *src, size_t len)` | moves `len` bytes from `src` to `dest`, overwriting `src` if it overlaps with `dest` safely                                            |
| `prekernel_memcmp(const void *a, const void *b, size_t len)` | compares `len` bytes between `a` and `b`, returning `a[n] - b[n]` for the first unequal byte, or 0 if all bytes are equal              |
| `prekernel_strlen(const char *s)`                            | returns the number of bytes in `s` until the first NUL byte (excluding the NUL byte itself)                                            |
| `prekernel_strcmp(const char *a, const char *b)`             | compares the bytes between strings `a` and `b` until the first NUL byte, returning `a[n] - b[n]` if not equal, or 0 if all bytes equal |

The following functions are also aliased, due to compilers emitting calls to them even in freestanding environments: `memset`, `memcpy`, `memmove`, `memcmp`.

## Prekernel printf()

An implementation of `printf` is provided, sinking the output into the early output device via `prekernel_arch_putc()`. Supported format specifiers are:

- `0` - zero pad
- `-` - format left
- `#` - format as hexadecimal
- `l` - long versions of format specifiers
- `d`/`i` - integer
- `u` - unsigned integer
- `X`/`x` - hexadecimal integer (upper or lowercase)
- `p` - pointer
- `s` - string
- `c` - character
- `%` - literal `%`

This function may not be used before the early console is initialized.
