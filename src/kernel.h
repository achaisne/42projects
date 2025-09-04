#ifndef KERNEL_SHIM_H
#define KERNEL_SHIM_H

/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#include "architecture/x86.h"

#endif /* KERNEL_SHIM_H */
