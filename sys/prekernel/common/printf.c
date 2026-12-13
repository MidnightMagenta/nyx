#include <prekernel/arch.h>
#include <prekernel/prekernel.h>

#include <sys/stdarg.h>
#include <sys/stddef.h>
#include <sys/types.h>

#define FMT_ZERO_PAD (1 << 0)
#define FMT_LEFT     (1 << 1)
#define FMT_ALT      (1 << 2)
#define FMT_UPPER    (1 << 3)

static void prekernel_puts(const char *s, size_t len) {
    while (len--) {
        if (*s == '\n') { prekernel_arch_putc('\r'); }
        prekernel_arch_putc(*s++);
    }
}

static void prekernel_pad(char c, int count) {
    while (count-- > 0) { prekernel_puts(&c, 1); }
}

static int prekernel_print_num(u64 v, bool negative, unsigned base, int width, int flags) {
    const char *digits = (flags & FMT_UPPER) ? "0123456789ABCDEF" : "0123456789abcdef";
    char        buf[24];
    int         len, prefix_len, total;

    len = 0;
    do {
        buf[sizeof(buf) - 1 - len++] = digits[v % base];
        v /= base;
    } while (v);

    prefix_len = negative ? 1 : ((flags & FMT_ALT) && base == 16) ? 2 : 0;
    total      = len + prefix_len;

    if (!(flags & (FMT_LEFT | FMT_ZERO_PAD))) { prekernel_pad(' ', width - total); }

    if (negative) {
        prekernel_puts("-", 1);
    } else if (prefix_len) {
        prekernel_puts((flags & FMT_UPPER) ? "0X" : "0x", 2);
    }

    if (flags & FMT_ZERO_PAD) { prekernel_pad('0', width - total); }
    prekernel_puts(&buf[sizeof(buf) - len], len);
    if (flags & FMT_LEFT) { prekernel_pad(' ', width - total); }

    return width > total ? width : total;
}

int prekernel_vprintf(const char *fmt, va_list args) {
    int written = 0;

    while (*fmt) {
        int  flags = 0;
        int  width = 0;
        int  lng   = 0;
        u64  uv;
        s64  sv;
        char c;

        if (*fmt != '%') {
            prekernel_puts(fmt++, 1);
            written++;
            continue;
        }
        fmt++;

        for (;; fmt++) {
            if (*fmt == '0') {
                flags |= FMT_ZERO_PAD;
            } else if (*fmt == '-') {
                flags |= FMT_LEFT;
            } else if (*fmt == '#') {
                flags |= FMT_ALT;
            } else {
                break;
            }
        }
        if (flags & FMT_LEFT) { flags &= ~FMT_ZERO_PAD; }

        while (*fmt >= '0' && *fmt <= '9') { width = width * 10 + (*fmt++ - '0'); }

        while (*fmt == 'l' || *fmt == 'z') {
            lng++;
            fmt++;
        }

        switch (*fmt) {
            case 'd':
            case 'i':
                sv = lng ? va_arg(args, s64) : va_arg(args, int);
                uv = sv < 0 ? -(u64) sv : (u64) sv;
                written += prekernel_print_num(uv, sv < 0, 10, width, flags);
                break;
            case 'u':
                uv = lng ? va_arg(args, u64) : va_arg(args, unsigned int);
                written += prekernel_print_num(uv, false, 10, width, flags);
                break;
            case 'X':
                flags |= FMT_UPPER;
                [[fallthrough]];
            case 'x':
                uv = lng ? va_arg(args, u64) : va_arg(args, unsigned int);
                written += prekernel_print_num(uv, false, 16, width, flags);
                break;
            case 'p':
                uv = (u64) va_arg(args, void *);
                written += prekernel_print_num(uv, false, 16, 18, flags | FMT_ALT | FMT_ZERO_PAD);
                break;
            case 's': {
                const char *s = va_arg(args, const char *);
                int         len;

                if (!s) { s = "(null)"; }
                len = (int) prekernel_strlen(s);
                if (!(flags & FMT_LEFT)) { prekernel_pad(' ', width - len); }
                prekernel_puts(s, len);
                if (flags & FMT_LEFT) { prekernel_pad(' ', width - len); }
                written += width > len ? width : len;
            } break;
            case 'c':
                c = (char) va_arg(args, int);
                prekernel_puts(&c, 1);
                written++;
                break;
            case '%':
                prekernel_puts("%", 1);
                written++;
                break;
            case '\0':
                return written;
            default:
                prekernel_puts("%", 1);
                prekernel_puts(fmt, 1);
                written += 2;
                break;
        }
        fmt++;
    }

    return written;
}

int prekernel_printf(const char *fmt, ...) {
    va_list args;
    int     written;

    va_start(args, fmt);
    written = prekernel_vprintf(fmt, args);
    va_end(args);

    return written;
}

void __noreturn prekernel_panic(const char *fmt, ...) {
    va_list args;

    prekernel_printf("prekernel: panic: ");
    va_start(args, fmt);
    prekernel_vprintf(fmt, args);
    va_end(args);
    prekernel_printf("\n");

    prekernel_arch_halt();
}
