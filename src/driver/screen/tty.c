#include "screen.h"
#include "tty.h"
#include "kernel.h"

static char tty_buffers[NUM_TTYS][VGA_WIDTH * VGA_HEIGHT * 2];
static int active_tty = 0;
int tty_current(void)
{
    return active_tty;
}
static char tty_colors[NUM_TTYS] = {0x07, 0x07, 0x07, 0x07};
static int tty_cursor_col[NUM_TTYS] = {0};
static int tty_cursor_row[NUM_TTYS] = {0};

void tty_scroll(void)
{
    char *buf = tty_buffers[active_tty];
    for (int r = 1; r < VGA_HEIGHT; r++)
    {
        for (int c = 0; c < VGA_WIDTH; c++)
        {
            int from = (r * VGA_WIDTH + c) * 2;
            int to = ((r - 1) * VGA_WIDTH + c) * 2;
            buf[to] = buf[from];
            buf[to + 1] = buf[from + 1];
        }
    }
    for (int c = 0; c < VGA_WIDTH; c++)
    {
        int idx = ((VGA_HEIGHT - 1) * VGA_WIDTH + c) * 2;
        buf[idx] = ' ';
        buf[idx + 1] = VGA_LIGHT_GRAY; // Default color on new line
    }
}

void tty_init(void)
{
    for (int i = 0; i < NUM_TTYS; i++)
    {
        char *buf = tty_buffers[i];
        for (int j = 0; j < VGA_WIDTH * VGA_HEIGHT; j++)
        {
            buf[j * 2] = ' ';
            buf[j * 2 + 1] = VGA_LIGHT_GRAY;
        }
        buf[0] = '4';
        buf[1] = 0x1E;
        buf[2] = '2';
        buf[3] = 0x1E;
        buf[4] = '>';
        buf[6] = ' ';
        tty_cursor_col[i] = 4;
        tty_cursor_row[i] = 0;
    }
}

void tty_putc(char c)
{
    char *buf = tty_buffers[active_tty];
    int *col = &tty_cursor_col[active_tty];
    int *row = &tty_cursor_row[active_tty];
    char color = tty_colors[active_tty];

    if (c == '\n')
    {
        *col = 0;
        (*row)++;
    }
    else
    {
        // écrase le caractère à la position du curseur
        int pos = *row * VGA_WIDTH + *col;
        buf[pos * 2] = c;
        buf[pos * 2 + 1] = color;
        (*col)++;
    }

    if (*col >= VGA_WIDTH)
    {
        *col = 0;
        (*row)++;
    }
    if (*row >= VGA_HEIGHT)
    {
        tty_scroll();
        *row = VGA_HEIGHT - 1;
    }
    screen_update_buffer(buf, *col, *row);
}

void tty_backspace(void)
{
    char *buf = tty_buffers[active_tty];
    int *col = &tty_cursor_col[active_tty];
    int *row = &tty_cursor_row[active_tty];
    char color = tty_colors[active_tty];

    int pos = *row * VGA_WIDTH + *col;

    // Si on n'est pas en début de ligne, on recule le curseur
    if (*col > 0)
    {
        (*col)--;
        pos--;
    }
    else if (*row > 0)
    {
        (*row)--;
        *col = VGA_WIDTH - 1;
        pos = *row * VGA_WIDTH + *col;
    }
    else
    {
        // Déjà en haut à gauche, rien à faire
        screen_update_buffer(buf, *col, *row);
        return;
    }

    // Efface le caractère précédent
    buf[pos * 2] = ' ';
    buf[pos * 2 + 1] = color;
    screen_update_buffer(buf, *col, *row);
}

void tty_putstr(const char *str)
{
    while (*str)
    {
        tty_putc(*str++);
    }
    screen_update_buffer(tty_buffers[active_tty], tty_cursor_col[active_tty], tty_cursor_row[active_tty]);
}

void tty_switch(int n)
{
    if (n < 0 || n >= NUM_TTYS)
        return;
    active_tty = n;
    screen_update_buffer(tty_buffers[active_tty], tty_cursor_col[active_tty], tty_cursor_row[active_tty]);
}

void tty_set_color(char fg, char bg)
{
    if (fg < 0)
        fg = 0;
    if (fg > 0xF)
        fg = 0xF;
    if (bg < 0)
        bg = 0;
    if (bg > 0xF)
        bg = 0xF;
    tty_colors[active_tty] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void tty_clear(void)
{
    char *buf = tty_buffers[active_tty];
    uint16_t pattern = ((unsigned char)VGA_LIGHT_GRAY << 8) | ' ';
    uint16_t *buf16 = (uint16_t *)buf;
    for (int j = 0; j < VGA_WIDTH * VGA_HEIGHT; j++)
        buf16[j] = pattern;
    tty_cursor_col[active_tty] = 0;
    tty_cursor_row[active_tty] = 0;
    screen_update_buffer(buf, 0, 0);
}