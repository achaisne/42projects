/*
Exemple d'utilisation :

#include "PS2.h"

void keyboard_poll() {
    ps2_key_event_t ev = ps2_read_event();
    if (ev.ascii) {
        // Afficher le caractère
        tty_putc(ev.ascii);
    } else if (ev.special) {
        // Gérer les touches spéciales (F1-F12)
        printk("Touche spéciale F%d\n", ev.special);
        if (ev.mods & PS2_MOD_ALT) {
            printk("(avec Alt)\n");
        }
    }
    // Pour détecter une combinaison :
    if ((ev.mods & PS2_MOD_CTRL) && ev.ascii == 'c') {
        printk("Ctrl+C détecté\n");
    }
}
*/

#include "PS2.h"
#include "tty.h"
#include "printk.h"
#include "kernel.h"

// Scancode to ASCII table (US QWERTY, partial)
static const char scancode_ascii[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', /* 0x0 - 0xE */
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',  /* 0xF - 0x1C */
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',          /* 0x1D - 0x29 */
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,            /* 0x2A - 0x35 */
    0, 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                        /* 0x36 - 0x47 */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                          /* 0x48 - 0x57 */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0                           /* 0x58 - 0x7F */
};

// Table for characters with Shift (US QWERTY)
static const char scancode_shift_ascii[128] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    0, 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static int shift_pressed = 0;
static int ctrl_pressed = 0;
static int alt_pressed = 0;
static int caps_lock = 0;

// Debounce clavier : 1 = pressée, 0 = relâchée
static bool key_state[256] = {0};

static char decode_scancode(unsigned char scancode)
{
    char c = 0;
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

// void ps2_handle_scancode(unsigned char scancode)
// {
//     bool is_release = scancode & 0x80;
//     unsigned char key = scancode & 0x7F;

//     // Touches spéciales
//     if (scancode == 0x2A || scancode == 0x36)
//         shift_pressed = 1;
//     else if (scancode == (0x2A | 0x80) || scancode == (0x36 | 0x80))
//         shift_pressed = 0;
//     else if (scancode == 0x1D)
//         ctrl_pressed = 1;
//     else if (scancode == (0x1D | 0x80))
//         ctrl_pressed = 0;
//     else if (scancode == 0x38)
//     {
//         printk("Alt pressed\n");
//         alt_pressed = 1;
//     }
//     else if (scancode == (0x38 | 0x80))
//     {
//         printk("Alt release\n");
//         alt_pressed = 0;
//     }
//     else if (scancode == 0x3A)
//         caps_lock = !caps_lock;
//     else if (alt_pressed && scancode >= 0x3B && scancode <= 0x3E)
//     {
//         int screen_num = scancode - 0x3B;
//         tty_switch(screen_num);
//     }

// // Debounce : n'affiche le caractère que sur make (première pression)
// if (is_release)
// {
//     key_state[key] = 0;
// }
// else
// {
//     if (!key_state[key])
//     {
//         key_state[key] = 1;
//         printk("keyboard: key down scancode 0x%02X\n", scancode);
//         char c = decode_scancode(key);
//         if (c)
//         {
//             tty_putc(c);
//         }
//     }
//     // Sinon, ignorer (touche maintenue)
// }
// }

// Codes spéciaux pour les touches de fonction (F1-F12)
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

// Modificateurs
#define PS2_MOD_SHIFT 0x01
#define PS2_MOD_CTRL 0x02
#define PS2_MOD_ALT 0x04
#define PS2_MOD_CAPS 0x08

ps2_key_event_t ps2_read_event()
{
    ps2_key_event_t event = {0, 0, 0, 0};
    while (inb(0x64) & 0x01)
    {
        unsigned char scancode = inb(0x60);
        event.scancode = scancode;

        // Ignorer les scancodes de statut/ACK
        if (scancode == 0 || scancode == 0xFA || scancode == 0xFE)
            continue;

        bool is_release = scancode & 0x80;
        unsigned char key = scancode & 0x7F;

        // Mettre à jour l'état des touches spéciales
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
            // Remplir les modificateurs
            if (shift_pressed)
                event.mods |= PS2_MOD_SHIFT;
            if (ctrl_pressed)
                event.mods |= PS2_MOD_CTRL;
            if (alt_pressed)
                event.mods |= PS2_MOD_ALT;
            if (caps_lock)
                event.mods |= PS2_MOD_CAPS;

            // Gérer les touches de fonction (F1-F12)
            if (scancode >= 0x3B && scancode <= 0x44)
            {
                event.special = (scancode - 0x3A); // F1=1, F12=12
                return event;
            }

            // Gérer les touches classiques
            char c = decode_scancode(key);
            if (c)
            {
                event.ascii = c;
                return event;
            }
            // Sinon, touche non mappée ou spéciale
            // On peut ajouter d'autres cas ici si besoin
        }
    }
    return event; // ascii=0, special=0 si rien
}

int ps2_can_read()
{
    return (inb(0x64) & 0x01);
}
