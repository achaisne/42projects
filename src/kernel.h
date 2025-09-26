/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "x86.h"
#include "interrupts.h"

/**
 * @brief Aligns x up to the next multiple of align
 */
#define ALIGN_UP(x, align) (((x) + ((align) - 1)) & ~((align) - 1)) ///< Aligns x up to the next multiple of align

/**
 * @brief Kernel panic handler
 * @param msg Error message
 * @param fatal true = stop kernel, false = only print
 */
void kernel_panic(const char *msg, bool fatal);
