
#pragma once

#include "kernel.h"


/**
 * @brief Kernel-level printf-like function for formatted output.
 * @param fmt Format string
 * @param ... Variable arguments for formatting
 */
void printk(const char *fmt, ...);
