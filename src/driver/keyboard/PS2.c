#include "PS2.h"
#include "tty.h"
#include "printk.h"

// Scancode to ASCII table (US QWERTY, partial)
static const uint8_t scancode_ascii[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', /* 0x0 - 0xE */
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',  /* 0xF - 0x1C */
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',          /* 0x1D - 0x29 */
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,            /* 0x2A - 0x35 */
    0, 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                        /* 0x36 - 0x47 */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                          /* 0x48 - 0x57 */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0                           /* 0x58 - 0x7F */
};

// Table for characters with Shift (US QWERTY)
static const uint8_t scancode_shift_ascii[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    0, 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static bool shift_pressed = false;
static bool ctrl_pressed = false;
static bool alt_pressed = false;
static bool caps_lock = false;

// Debounce clavier : 1 = pressée, 0 = relâchée
static bool key_state[256] = {0};

static uint8_t decode_scancode(uint8_t scancode)
{
    uint8_t c = 0;
    if ((scancode >= 0x10 && scancode <= 0x19) || // QWERTYUIOP
        (scancode >= 0x1E && scancode <= 0x26) || // ASDFGHJKL
        (scancode >= 0x2C && scancode <= 0x32))   // ZXCVBNM
    {
        int upper = (shift_pressed ^ caps_lock);
        c = scancode_ascii[scancode];
        if (upper && c >= 'a' && c <= 'z')
            c = c - 'a' + 'A';
        else if (!upper && c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
    }
    else if (shift_pressed && scancode_shift_ascii[scancode])
        c = scancode_shift_ascii[scancode];
    else
        c = scancode_ascii[scancode];
    return c;
}

ps2_key_event_t ps2_read_event()
{
    ps2_key_event_t event = {0, 0, 0, 0};
    while (inb(0x64) & 0x01)
    {
        uint8_t scancode = inb(0x60);
        event.scancode = scancode;

        if (scancode == 0 || scancode == 0xFA || scancode == 0xFE)
            continue;

        bool is_release = (scancode & 0x80) != 0;
        uint8_t key = scancode & 0x7F;

        if (scancode == 0x2A || scancode == 0x36)
            shift_pressed = 1;
        else if (scancode == (0x2A | 0x80) || scancode == (0x36 | 0x80))
            shift_pressed = 0;
        else if (scancode == 0x1D)
            ctrl_pressed = 1;
        else if (scancode == (0x1D | 0x80))
            ctrl_pressed = 0;
        else if (scancode == 0x38)
            alt_pressed = 1;
        else if (scancode == (0x38 | 0x80))
            alt_pressed = 0;
        else if (scancode == 0x3A)
            caps_lock = !caps_lock;

        if (is_release)
        {
            key_state[key] = 0;
        }
        else if (!key_state[key] && scancode < 0x80)
        {
            key_state[key] = 1;
            if (shift_pressed)
                event.mods |= PS2_MOD_SHIFT;
            if (ctrl_pressed)
                event.mods |= PS2_MOD_CTRL;
            if (alt_pressed)
                event.mods |= PS2_MOD_ALT;
            if (caps_lock)
                event.mods |= PS2_MOD_CAPS;

            if (scancode >= 0x3B && scancode <= 0x44)
            {
                event.special = (scancode - 0x3A); // F1=1, F12=12
                return event;
            }

            uint8_t c = decode_scancode(key);
            if (c)
            {
                event.ascii = c;
                return event;
            }
        }
    }
    return event; // ascii=0, special=0 si rien
}

bool ps2_can_read()
{
    return (inb(0x64) & 0x01) != 0;
}
