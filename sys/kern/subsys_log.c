#include <sys/kernel.h>

int __subsys_log_global_level = CONFIG_PRINTK_VERBOSITY;

DEFINE_SUBSYS_LOG(log_generic, "kernel", CONFIG_PRINTK_VERBOSITY);
