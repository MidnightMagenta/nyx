#include <prekernel/prekernel.h>

#include <sys/stddef.h>

void *prekernel_memset(void *dest, int c, size_t len) {
    unsigned char *d = dest;
    while (len--) { *d++ = (unsigned char) c; }
    return dest;
}

void *prekernel_memcpy(void *dest, const void *src, size_t len) {
    unsigned char       *d = dest;
    const unsigned char *s = src;
    while (len--) { *d++ = *s++; }
    return dest;
}

void *prekernel_memmove(void *dest, const void *src, size_t len) {
    unsigned char       *d = dest;
    const unsigned char *s = src;

    if (d < s) { return prekernel_memcpy(dest, src, len); }

    d += len;
    s += len;
    while (len--) { *--d = *--s; }
    return dest;
}

int prekernel_memcmp(const void *a, const void *b, size_t len) {
    const unsigned char *pa = a;
    const unsigned char *pb = b;

    for (; len; --len, ++pa, ++pb) {
        if (*pa != *pb) { return *pa - *pb; }
    }
    return 0;
}

size_t prekernel_strlen(const char *s) {
    size_t len = 0;
    while (s[len]) { len++; }
    return len;
}

int prekernel_strcmp(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return (unsigned char) *a - (unsigned char) *b;
}

void *memset(void *dest, int c, size_t len) __attribute__((alias("prekernel_memset")));
void *memcpy(void *dest, const void *src, size_t len) __attribute__((alias("prekernel_memcpy")));
void *memmove(void *dest, const void *src, size_t len) __attribute__((alias("prekernel_memmove")));
int   memcmp(const void *a, const void *b, size_t len) __attribute__((alias("prekernel_memcmp")));
