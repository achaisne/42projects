#include "driver/screen/screen.h"
#include "driver/screen/tty.h"
#include "kernel.h"

/**
 * @brief Buffers for each TTY (virtual screen)
 */
static char tty_buffers[NUM_TTYS][VGA_WIDTH * VGA_HEIGHT * 2];
static int32_t active_tty = 0;

static uint8_t tty_colors[NUM_TTYS] = {0x07, 0x07, 0x07, 0x07};
static int32_t tty_cursor_col[NUM_TTYS] = {0};
static int32_t tty_cursor_row[NUM_TTYS] = {0};

int32_t tty_current()
{
    return active_tty;
}

/**
 * @brief Scroll the current TTY buffer up by one line.
 */
void tty_scroll()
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

/**
 * @brief Initialize TTYs (virtual screens)
 */
void tty_init()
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

/**
 * @brief Print a character to the current TTY
 * @param c Character to print
 */
void tty_putc(uint8_t c)
{
    char *buf = tty_buffers[active_tty];
    int32_t *col = &tty_cursor_col[active_tty];
    int *row = &tty_cursor_row[active_tty];
    char color = tty_colors[active_tty];

    if (c == '\n')
    {
        *col = 0;
        (*row)++;
    }
    else
    {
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
    // Le refresh est désormais fait par l'interruption timer
}

/**
 * @brief Remove the last character from the current TTY buffer and update the cursor.
 */
void tty_backspace()
{
    char *buf = tty_buffers[active_tty];
    int *col = &tty_cursor_col[active_tty];
    int *row = &tty_cursor_row[active_tty];
    char color = tty_colors[active_tty];

    int pos = *row * VGA_WIDTH + *col;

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
        // Le refresh est désormais fait par l'interruption timer
        return;
    }

    buf[pos * 2] = ' ';
    buf[pos * 2 + 1] = color;
    // Le refresh est désormais fait par l'interruption timer
}

void tty_putstr(const char *str)
{
    while (*str)
    {
        tty_putc(*str++);
    }
    // Le refresh est désormais fait par l'interruption timer
}

void tty_switch(int32_t n)
{
    if (n < 0 || n >= NUM_TTYS)
        return;
    active_tty = n;
    // Le refresh est désormais fait par l'interruption timer
}

void tty_set_color(uint8_t fg, uint8_t bg)
{
    // fg est non signé, donc inutile de tester fg < 0
    if (fg > 0xF)
        fg = 0xF;
    // bg est non signé, donc inutile de tester bg < 0
    if (bg > 0xF)
        bg = 0xF;
    tty_colors[active_tty] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void tty_clear()
{
    char *buf = tty_buffers[active_tty];
    uint16_t pattern = ((unsigned char)VGA_LIGHT_GRAY << 8) | ' ';
    uint16_t *buf16 = (uint16_t *)buf;
    for (int j = 0; j < VGA_WIDTH * VGA_HEIGHT; j++)
        buf16[j] = pattern;
    tty_cursor_col[active_tty] = 0;
    tty_cursor_row[active_tty] = 0;
    // Le refresh est désormais fait par l'interruption timer
}

/**
 * @brief Refresh the current TTY display from its buffer (called by timer interrupt)
 */
void tty_refresh(void)
{
    screen_update_buffer(tty_buffers[active_tty], tty_cursor_col[active_tty], tty_cursor_row[active_tty]);
}