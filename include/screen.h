#ifndef SCREEN_H
#define SCREEN_H

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_ADDRESS 0xB8000

#include "kernel.h"

// Update the VGA buffer at position (col, row)
void screen_update_buffer(const char *buf, int col, int row);

#endif // SCREEN_H
