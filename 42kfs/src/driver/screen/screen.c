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
    int32_t idx = (row * VGA_WIDTH + col) * 2;
    for (int32_t i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i++)
    {
        if (i == idx || i == idx + 1)
        {
            continue; // On ne touche pas à la case du curseur
        }
        ((volatile uint8_t *)VGA_ADDRESS)[i] = buf[i];
    }
    // Curseur visible : on inverse la couleur du caractère courant
    volatile uint8_t *video = (volatile uint8_t *)VGA_ADDRESS;
    // On récupère le caractère et sa couleur
    char ch = buf[idx];
    uint8_t attr = buf[idx + 1];
    // On affiche le caractère courant mais avec la couleur inversée (fg <-> bg)
    uint8_t fg = attr & 0x0F;
    uint8_t bg = (attr & 0xF0) >> 4;
    video[idx] = ch;
    video[idx + 1] = (fg << 4) | bg; // Inverse fg/bg pour le curseur
    static int32_t last_col = -1;
    static int32_t last_row = -1;
    if (col != last_col || row != last_row)
    {
        move_screen_cursor(col, row);
        last_col = col;
        last_row = row;
    }
}
