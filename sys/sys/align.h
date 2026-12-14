#ifndef _NYX_ALIGN_H
#define _NYX_ALIGN_H

/**
 * @brief Align @p v upwards to the next @p a boundary
 * @param v The value to align
 * @param a Alignment
 */
#define ALIGN_UP(v, a)                                                                                                 \
    ({                                                                                                                 \
        __typeof__(v) _au_v = (v);                                                                                     \
        __typeof__(v) _au_a = (a);                                                                                     \
        (_au_v + _au_a - 1) & ~(_au_a - 1);                                                                            \
    })

/**
 * @brief Align @p v downward to the next @p a boundary
 * @param v The value to align
 * @param a Alignment
 */
#define ALIGN_DOWN(v, a)                                                                                               \
    ({                                                                                                                 \
        __typeof__(v) _ad_v = (v);                                                                                     \
        __typeof__(v) _ad_a = (a);                                                                                     \
        _ad_v & ~(_ad_a - 1);                                                                                          \
    })

#endif
