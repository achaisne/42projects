
/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#pragma once

#include "architecture/x86.h"

