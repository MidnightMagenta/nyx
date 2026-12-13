# Prekernel arch support functions

Each architecture supported by the prekernel must implement the following functions, declared in `sys/prekernel/include/prekernel/arch.h`.

## `prekernel_arch_enter_kernel()`

```{doxygenfunction} prekernel_arch_enter_kernel
```

## `prekernel_arch_halt()`

```{doxygenfunction} prekernel_arch_halt
```

## `prekernel_arch_pgtable_create()`

```{doxygenfunction} prekernel_arch_pgtable_create
```

## `prekernel_arch_map()`

```{doxygenfunction} prekernel_arch_map
```

## `prekernel_arch_console_init()`

```{doxygenfunction} prekernel_arch_console_init
```

## `prekernel_arch_putc()`

```{doxygenfunction} prekernel_arch_putc
```
