# Kernel logging support

The kernel logging support is defined in `sys/sys/kernel.h`. It allows declaring per subsystem named logs, with different log levels.
A global `__subsys_log_global_level` variable contains the max level to which all subsystem logs are bounded.
If the subsystem log level is higher than the level of `__subsys_log_global_level`, that log will not be printed.

A subsys log contains information about it's log level, as well as a prefix to apply to log messages. Conventionally that prefix is the subsystem name.

## Subsys log levels

Subsys log level is an integer value representing the **lowest** priority log value to print. For example, setting the log level to 3 will also allow printing of log levels 2 and 1.
Log level 0 means "do not print logs".

Subsys log supports 4 log levels:

| level     | value | remarks                                                    |
| --------- | ----- | ---------------------------------------------------------- |
| LOG_NONE  | 0     | Do not print any log                                       |
| LOG_ERR   | 1     | Print only errors                                          |
| LOG_WARN  | 2     | Print warnings and errors                                  |
| LOG_INFO  | 3     | Print verbose info, warnings, and errors                   |
| LOG_DEBUG | 4     | Print debug information, verbose info, warnings and errors |

## Default log output

The kernel provides a default subsys log `log_generic` declared in the `sys/sys/kernel.h` header. It may be used by any core kernel subsystem which doesn't declare it's own log. It will print with the prefix `[kernel]:`.

## Declaring a subsys log

A subsys log may be declared using the macro `DECLARE_SUBSYS_LOG`, which takes the parameter containing the name of the log variable. It is also required to define the subsys log in exactly one place using the `DEFINE_SUBSYS_LOG` macro.

```{doxygendefine} DECLARE_SUBSYS_LOG
:project: nyx
```

```{doxygendefine} DEFINE_SUBSYS_LOG
:project: nyx
```

## Logging functions

Logging to a subsystem log may be done by utilizing the following macros

```{doxygendefine} pr_error
:project: nyx
```

```{doxygendefine} pr_warn
:project: nyx
```

```{doxygendefine} pr_info
:project: nyx
```

```{doxygendefine} pr_debug
:project: nyx
```

## Implementation of subsys log

> [!warning]
> the private elements of this implementation described in this section may change in the future.

Subsys log is implemented via a custom linker section `.subsys_log` containing all entries of the subsys log defined with `DEFINE_SUBSYS_LOG`.

Each subsys log entry is composed of `struct subsys_log`

```{doxygenstruct} subsys_log
:members:
:undoc-members:
```

During each call to subsys log `pr_*` functions, the internal macro `__PR` is invoked with the log level corresponding to the `pr_*` macro (e.g. `LOG_WARN` for `pr_warn`). The requested level is first compared with the global subsys log level, and then compared with the subsys log's entry log level.
If the requested log level is equal or less than both the global and subsys log levels, `printk()` is invoked with the appropriate prefix, the format string, and the variadic arguments passed to the macro.
