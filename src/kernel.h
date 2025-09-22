
/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#pragma once

#define ALIGN_UP(x, align) (((x) + ((align) - 1)) & ~((align) - 1))

#include "architecture/x86.h"
#include "architecture/interrupts.h"
