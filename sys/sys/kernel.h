#ifndef _NYX_KERNEL_H
#define _NYX_KERNEL_H

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof(*arr))

#define IS_POWER_OF_TWO(x) ((x) && !((x) & ((x) - 1)))

#define container_of(ptr, type, member) ((type *) ((char *) (ptr) - offsetof(type, member)))

#include <sys/printk.h>

enum {
    LOG_NONE  = 0,
    LOG_ERR   = 1,
    LOG_WARN  = 2,
    LOG_INFO  = 3,
    LOG_DEBUG = 4,
};

struct subsys_log {
    const char *name;
    int         level;
};

/**
 * @brief Declares a subsys log as an extern variable
 * @param varname the name of the subsys log
 */
#define DECLARE_SUBSYS_LOG(varname) extern struct subsys_log *__##varname##_ptr

/**
 * @brief Defines the subsys log.
 * This must be specified EXACTLY ONCE per subsys log
 * @param varname The name of the subsys log
 * @param subsys_name The name of the subsystem, used as the log line prefix
 * @param default_level The level to which the log is initialized to at boot
 */
#define DEFINE_SUBSYS_LOG(varname, subsys_name, default_level)                                                         \
    static struct subsys_log varname = {.name = subsys_name, .level = default_level};                                  \
    struct subsys_log       *__##varname##_ptr __attribute__((section(".subsys_logs"), used)) = &varname

DECLARE_SUBSYS_LOG(log_generic);

extern int __subsys_log_global_level;

#define __PR(req_level, subsys, f, ...)                                                                                \
    do {                                                                                                               \
        if (__subsys_log_global_level >= req_level && (__##subsys##_ptr)->level >= req_level) {                        \
            printk("[%s]: " f, (__##subsys##_ptr)->name, ##__VA_ARGS__);                                               \
        }                                                                                                              \
    } while (0)

/**
 * @brief Prints an error at or above LOG_ERROR
 * @param subsys The subsys log to which to direct the output
 * @param f printf-style format string
 * @param ... Argments for @p f
 */
#define pr_error(subsys, f, ...) __PR(LOG_ERR, subsys, f, ##__VA_ARGS__)
/**
 * @brief Prints a warning at or above LOG_WARN
 * @param subsys The subsys log to which to direct the output
 * @param f printf-style format string
 * @param ... Argments for @p f
 */
#define pr_warn(subsys, f, ...) __PR(LOG_WARN, subsys, f, ##__VA_ARGS__)
/**
 * @brief Prints verbose info at or above LOG_INFO
 * @param subsys The subsys log to which to direct the output
 * @param f printf-style format string
 * @param ... Argments for @p f
 */
#define pr_info(subsys, f, ...) __PR(LOG_INFO, subsys, f, ##__VA_ARGS__)
/**
 * @brief Prints debug info at or above LOG_DEBUG
 * @param subsys The subsys log to which to direct the output
 * @param f printf-style format string
 * @param ... Argments for @p f
 */
#define pr_debug(subsys, f, ...) __PR(LOG_DEBUG, subsys, f, ##__VA_ARGS__)

#endif
