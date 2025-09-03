#include "screen.h"
#include "kernel.h"

void move_screen_cursor(int col, int row)
{
    if (col < 0)
        col = 0;
    if (col >= VGA_WIDTH)
        col = VGA_WIDTH - 1;
    if (row < 0)
        row = 0;
    if (row >= VGA_HEIGHT)
        row = VGA_HEIGHT - 1;
    unsigned short pos = row * VGA_WIDTH + col;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (unsigned char)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

void screen_update_buffer(const char *buf, int col, int row)
{
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i++)
        ((volatile char *)VGA_ADDRESS)[i] = buf[i];
    int idx = (row * VGA_WIDTH + col) * 2;
    volatile char *video = (volatile char *)VGA_ADDRESS;
    video[idx + 1] ^= 0x70; // Invert color at cursor position
    if (video[idx] == 0)
        video[idx] = ' ';
    move_screen_cursor(col, row);
}
