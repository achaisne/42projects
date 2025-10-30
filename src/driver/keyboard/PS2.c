#include "PS2.h"
#include "circular_queue.h"
#include "architecture/x86.h"

#include "idt.h"

#define PS2_DATA_PORT 0x60
#define PS2_STATUS_PORT 0x64

#define PS2_SPECIAL_NONE 0
#define PS2_SPECIAL_F1 1
#define PS2_SPECIAL_F2 2
#define PS2_SPECIAL_F3 3
#define PS2_SPECIAL_F4 4
#define PS2_SPECIAL_F5 5
#define PS2_SPECIAL_F6 6
#define PS2_SPECIAL_F7 7
#define PS2_SPECIAL_F8 8
#define PS2_SPECIAL_F9 9
#define PS2_SPECIAL_F10 10
#define PS2_SPECIAL_F11 11
#define PS2_SPECIAL_F12 12

#define PS2_MOD_SHIFT 0x01
#define PS2_MOD_CTRL 0x02
#define PS2_MOD_ALT 0x04
#define PS2_MOD_CAPS 0x08

static circular_queue_t ps2_queue;

static int shift_pressed = 0;
static int ctrl_pressed = 0;
static int alt_pressed = 0;
static int caps_lock = 0;
static keyboard_layout_t current_layout = LAYOUT_QWERTY;

static bool key_state[256] = {0};

// Scancode to ASCII table (US QWERTY, partial)
static const char scancode_ascii_qwerty[128] = {
    0,   27,   '1', '2', '3', '4', '5', '6',  '7', '8', '9', '0', '-', '=', '\b', '\t', 'q', 'w', 'e', 'r',  't',
    'y', 'u',  'i', 'o', 'p', '[', ']', '\n', 0,   'a', 's', 'd', 'f', 'g', 'h',  'j',  'k', 'l', ';', '\'', '`',
    0,   '\\', 'z', 'x', 'c', 'v', 'b', 'n',  'm', ',', '.', '/', 0,   0,   0,    ' ',  0,   0,   0,   0,    0,
    0,   0,    0,   0,   0,   0,   0,   0,    0,   0,   0,   0,   0,   0,   0,    0,    0,   0,   0,   0,    0,
    0,   0,    0,   0,   0,   0,   0,   0,    0,   0,   0,   0,   0,   0,   0,    0,    0,   0,   0};

static const char scancode_shift_ascii_qwerty[128] = {
    0,   27,  '!', '@', '#', '$', '%', '^',  '&', '*', '(', ')', '_', '+', '\b', '\t', 'Q', 'W', 'E', 'R', 'T',
    'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 0,   'A', 'S', 'D', 'F', 'G', 'H',  'J',  'K', 'L', ':', '"', '~',
    0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N',  'M', '<', '>', '?', 0,   0,   0,    ' ',  0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,    0,   0,   0,   0,   0,   0,   0,    0,    0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,   0,   0,    0,   0,   0,   0,   0,   0,   0,    0,    0,   0,   0};

// Scancode to ASCII table (French AZERTY, partial)
static const char scancode_ascii_azerty[128] = {
    0,   27,  '&', 0xE9, '"', '\'', '(', '-',  0xE8, '_', 0xE7, 0xE0, ')', '=', '\b', '\t', 'a', 'z', 'e', 'r',  't',
    'y', 'u', 'i', 'o',  'p', '^',  '$', '\n', 0,    'q', 's',  'd',  'f', 'g', 'h',  'j',  'k', 'l', 'm', 0xF9, 0xB2,
    0,   '*', 'w', 'x',  'c', 'v',  'b', 'n',  ',',  ';', ':',  '!',  0,   0,   0,    ' ',  0,   0,   0,   0,    0,
    0,   0,   0,   0,    0,   0,    0,   0,    0,    0,   0,    0,    0,   0,   0,    0,    0,   0,   0,   0,    0,
    0,   0,   0,   0,    0,   0,    0,   0,    0,    0,   0,    0,    0,   0,   0,    0,    0,   0,   0};

static const char scancode_shift_ascii_azerty[128] = {
    0,   27,   '1', '2', '3', '4',  '5',  '6',  '7', '8', '9', '0',  0xB0, '+', '\b', '\t', 'A', 'Z', 'E', 'R', 'T',
    'Y', 'U',  'I', 'O', 'P', 0xA8, 0xA3, '\n', 0,   'Q', 'S', 'D',  'F',  'G', 'H',  'J',  'K', 'L', 'M', '%', 0,
    0,   0xB5, 'W', 'X', 'C', 'V',  'B',  'N',  '?', '.', '/', 0xA7, 0,    0,   0,    ' ',  0,   0,   0,   0,   0,
    0,   0,    0,   0,   0,   0,    0,    0,    0,   0,   0,   0,    0,    0,   0,    0,    0,   0,   0,   0,   0,
    0,   0,    0,   0,   0,   0,    0,    0,    0,   0,   0,   0,    0,    0,   0,    0,    0,   0,   0};

// Scancode to ASCII table (French AZERTY MacBook, partial)
// Mac AZERTY uses @ instead of à, and has some different special chars
static const char scancode_ascii_azerty_mac[128] = {
    0,   27,  '&', 0xE9, '"', '\'', '(', 0xA7, '!', 0xE7, 0xE0, ')', '-', '\b', '\b', '\t', 'a', 'z', 'e', 'r',  't',
    'y', 'u', 'i', 'o',  'p', '^',  '$', '\n', 0,   'q',  's',  'd', 'f', 'g',  'h',  'j',  'k', 'l', 'm', 0xF9, '`',
    0,   '<', 'w', 'x',  'c', 'v',  'b', 'n',  ',', ';',  ':',  '=', 0,   0,    0,    ' ',  0,   0,   0,   0,    0,
    0,   0,   0,   0,    0,   0,    0,   0,    0,   0,    0,    0,   0,   0,    0,    0,    0,   0,   0,   0,    0,
    0,   0,   0,   0,    0,   0,    0,   0,    0,   0,    0,    0,   0,   0,    0,    0,    0,   0,   0};

static const char scancode_shift_ascii_azerty_mac[128] = {
    0,   27,  '1', '2', '3', '4',  '5', '6',  '7', '8', '9', '0', 0xB0, '_', '\b', '\t', 'A', 'Z', 'E', 'R', 'T',
    'Y', 'U', 'I', 'O', 'P', 0xA8, '*', '\n', 0,   'Q', 'S', 'D', 'F',  'G', 'H',  'J',  'K', 'L', 'M', '%', '#',
    0,   '>', 'W', 'X', 'C', 'V',  'B', 'N',  '?', '.', '/', '+', 0,    0,   0,    ' ',  0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,    0,   0,    0,   0,   0,   0,   0,    0,   0,    0,    0,   0,   0,   0,   0,
    0,   0,   0,   0,   0,   0,    0,   0,    0,   0,   0,   0,   0,    0,   0,    0,    0,   0,   0};

/**
 * @brief Initialize the PS/2 keyboard driver
 */
void ps2_init()
{
    ps2_queue.head = 0;
    ps2_queue.tail = 0;
    for (int i = 0; i < 256; i++)
    {
        key_state[i] = false;
    }
    shift_pressed = 0;
    ctrl_pressed = 0;
    alt_pressed = 0;
    caps_lock = 0;
    current_layout = LAYOUT_QWERTY;

    while (inb(PS2_STATUS_PORT) & 0x01)
    {
        (void)inb(PS2_DATA_PORT);
    }
}

/**
 * @brief Set keyboard layout
 * @param layout Layout to use (LAYOUT_QWERTY or LAYOUT_AZERTY)
 */
void ps2_set_layout(keyboard_layout_t layout)
{
    if (layout < LAYOUT_COUNT)
    {
        current_layout = layout;
    }
}

/**
 * @brief Get current keyboard layout
 * @return Current layout
 */
keyboard_layout_t ps2_get_layout(void)
{
    return current_layout;
}

/**
 * @brief Read a key event from the PS/2 queue
 * @return Key event structure
 */
ps2_key_event_t ps2_read_event()
{
    ps2_key_event_t event = {0};
    unsigned char ascii, mods, special, scancode;
    while (!ps2_can_read())
        __asm__ volatile("hlt");
    circular_queue_dequeue(&ps2_queue, &ascii);
    circular_queue_dequeue(&ps2_queue, &mods);
    circular_queue_dequeue(&ps2_queue, &special);
    circular_queue_dequeue(&ps2_queue, &scancode);
    event.ascii = (char)ascii;
    event.mods = mods;
    event.special = special;
    event.scancode = scancode;
    return event;
}

/**
 * @brief Check if a key event is available in the queue
 * @return Non-zero if available, zero otherwise
 */
int ps2_can_read()
{
    return (circular_queue_count(&ps2_queue) >= 4);
}

static char decode_scancode(unsigned char scancode)
{
    char c = 0;
    const char *ascii_table;
    const char *shift_table;

    // Select appropriate tables based on current layout
    switch (current_layout)
    {
    case LAYOUT_AZERTY:
        ascii_table = scancode_ascii_azerty;
        shift_table = scancode_shift_ascii_azerty;
        break;
    case LAYOUT_AZERTY_MAC:
        ascii_table = scancode_ascii_azerty_mac;
        shift_table = scancode_shift_ascii_azerty_mac;
        break;
    case LAYOUT_QWERTY:
    default:
        ascii_table = scancode_ascii_qwerty;
        shift_table = scancode_shift_ascii_qwerty;
        break;
    }

    if ((scancode >= 0x10 && scancode <= 0x19) || (scancode >= 0x1E && scancode <= 0x26) ||
        (scancode >= 0x2C && scancode <= 0x32))
    {
        int upper = (shift_pressed ^ caps_lock);
        c = ascii_table[scancode];
        if (upper && c >= 'a' && c <= 'z')
        {
            c = c - 'a' + 'A';
        }
        else if (!upper && c >= 'A' && c <= 'Z')
        {
            c = c - 'A' + 'a';
        }
    }
    else if (shift_pressed && shift_table[scancode])
    {
        c = shift_table[scancode];
    }
    else
    {
        c = ascii_table[scancode];
    }
    return c;
}

static void ps2_handle_scancode(uint8_t scancode)
{
    if (scancode == 0 || scancode == 0xFA || scancode == 0xFE || scancode == 0xE0 || scancode == 0xE1)
        return;

    bool is_release = scancode & 0x80;
    unsigned char key = scancode & 0x7F;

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
        return;
    }

    if (key_state[key])
        return;

    key_state[key] = 1;

    ps2_key_event_t event = {0};
    event.scancode = scancode;

    if (shift_pressed)
        event.mods |= PS2_MOD_SHIFT;
    if (ctrl_pressed)
        event.mods |= PS2_MOD_CTRL;
    if (alt_pressed)
        event.mods |= PS2_MOD_ALT;
    if (caps_lock)
        event.mods |= PS2_MOD_CAPS;

    if (key >= 0x3B && key <= 0x44)
        event.special = (key - 0x3A);

    char c = decode_scancode(key);
    if (c)
        event.ascii = c;

    if (event.ascii || event.special)
    {
        if (circular_queue_free_space(&ps2_queue) < 4)
            return;
        circular_queue_enqueue(&ps2_queue, event.ascii);
        circular_queue_enqueue(&ps2_queue, event.mods);
        circular_queue_enqueue(&ps2_queue, event.special);
        circular_queue_enqueue(&ps2_queue, event.scancode);
    }
}

/**
 * @brief Interrupt handler for PS/2 keyboard
 * @param frame Interrupt frame pointer
 */
void ps2_interrupt_handler(interrupt_frame_t *frame)
{
    (void)frame;
    while (inb(PS2_STATUS_PORT) & 0x01)
    {
        uint8_t scancode = inb(PS2_DATA_PORT);
        ps2_handle_scancode(scancode);
    }
}
