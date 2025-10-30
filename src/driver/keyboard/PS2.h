
#pragma once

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

// Modificateurs
#define PS2_MOD_SHIFT 0x01
#define PS2_MOD_CTRL 0x02
#define PS2_MOD_ALT 0x04
#define PS2_MOD_CAPS 0x08

/**
 * @brief Keyboard layout types
 */
typedef enum keyboard_layout_e
{
    LAYOUT_QWERTY = 0,     ///< US QWERTY layout
    LAYOUT_AZERTY = 1,     ///< French AZERTY layout (PC)
    LAYOUT_AZERTY_MAC = 2, ///< French AZERTY layout (MacBook)
    LAYOUT_COUNT           ///< Number of supported layouts
} keyboard_layout_t;

#include "kernel.h"

// Structure de retour d'un événement clavier
typedef struct
{
    uint8_t ascii;    // Caractère ASCII (0 si touche spéciale)
    uint8_t mods;     // Modificateurs : bit 0=Shift, 1=Ctrl, 2=Alt, 3=CapsLock
    uint8_t special;  // Code touche spéciale (F1-F12, etc.), 0 sinon
    uint8_t scancode; // Scancode brut
} ps2_key_event_t;

/**
 * @brief Initialize the PS/2 keyboard driver
 */
void ps2_init();

/**
 * @brief PS/2 keyboard interrupt handler (IRQ1)
 * @param frame Interrupt frame pointer
 */
void ps2_interrupt_handler(interrupt_frame_t *frame);

/**
 * @brief Read a key event from the PS/2 queue
 * @return Key event structure
 */
ps2_key_event_t ps2_read_event();

/**
 * @brief Check if a key event is available in the queue
 * @return Non-zero if available, zero otherwise
 */
int ps2_can_read();

/**
 * @brief Set keyboard layout
 * @param layout Layout to use (LAYOUT_QWERTY, LAYOUT_AZERTY, or LAYOUT_AZERTY_MAC)
 */
void ps2_set_layout(keyboard_layout_t layout);

/**
 * @brief Get current keyboard layout
 * @return Current layout
 */
keyboard_layout_t ps2_get_layout(void);

/**
 * @brief Interrupt handler for PS/2 keyboard
 * @param frame Interrupt frame pointer
 */
void ps2_interrupt_handler(interrupt_frame_t *frame);
