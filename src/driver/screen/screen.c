#include "screen.h"
#include "kernel.h"

/**
 * @brief Move the hardware screen cursor to the specified column and row.
 * @param col Column position (0-based)
 * @param row Row position (0-based)
 */
static void move_screen_cursor(int32_t col, int32_t row)
{
    if (col < 0)
        col = 0;
    if (col >= VGA_WIDTH)
        col = VGA_WIDTH - 1;
    if (row < 0)
        row = 0;
    if (row >= VGA_HEIGHT)
        row = VGA_HEIGHT - 1;
    uint16_t pos = row * VGA_WIDTH + col;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

/**
 * @brief Update the screen buffer with the contents of the provided buffer
 * @param buf Buffer containing screen data
 * @param col Cursor column
 * @param row Cursor row
 */
void screen_update_buffer(const char *buf, int32_t col, int32_t row)
{
    for (int32_t i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i++)
        ((volatile uint8_t *)VGA_ADDRESS)[i] = buf[i];
    int32_t idx = (row * VGA_WIDTH + col) * 2;
    volatile uint8_t *video = (volatile uint8_t *)VGA_ADDRESS;
    video[idx + 1] ^= 0x70;
    video[idx] = ' ';
    move_screen_cursor(col, row);
}
