#include <ulib_stddef.h>
#include <ulib_string.h>

void *memchr(const void *ptr, int v, size_t count) {
    const unsigned char *cptr   = (const unsigned char *) ptr;
    unsigned char        target = (unsigned char) v;
    while (count--) {
        if (*cptr == target) { return (void *) cptr; }
        cptr++;
    }
    return NULL;
}
