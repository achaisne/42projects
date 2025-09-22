
#pragma once

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_ADDRESS 0xB8000

#include "kernel.h"

/**
 * Update the screen buffer with the contents of the provided buffer.
 */
void screen_update_buffer(const char *buf, int32_t col, int32_t row);
