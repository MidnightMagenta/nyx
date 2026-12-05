#ifndef _NYX_EARLY_PRINTK_H
#define _NYX_EARLY_PRINTK_H

#include <sys/stdarg.h>

int early_vprintk(const char *fmt, va_list args);
int early_printk(const char *fmt, ...);

#endif
