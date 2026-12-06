#ifndef ULIB_STDIO_H
#define ULIB_STDIO_H

#include <ulib_stdarg.h>

int vsprintf(char *buf, const char *fmt, va_list args);
int sprintf(char *buf, const char *fmt, ...);
int printf(const char *fmt, ...);

#endif
