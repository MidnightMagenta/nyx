#ifndef ULIB_INTERNAL_COMPILER_H
#define ULIB_INTERNAL_COMPILER_H

#define __used        __attribute__((used))
#define __noreturn    __attribute__((noreturn))
#define __unreachable __builtin_unreachable()

#endif
