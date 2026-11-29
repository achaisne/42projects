
#pragma once

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_ADDRESS 0xB8000

#include "kernel.h"


/**
 * @brief Update the screen buffer with the contents of the provided buffer
 * @param buf Buffer containing screen data
 * @param col Cursor column
 * @param row Cursor row
 */
void screen_update_buffer(const char *buf, int32_t col, int32_t row);
