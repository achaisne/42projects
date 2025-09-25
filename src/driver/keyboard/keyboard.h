#pragma once

#include "PS2.h"


/**
 * @brief Initialize keyboard drivers and set up interrupts
 */
void keyboard_init();

/**
 * @brief Read a key event from keyboard (UART or PS/2)
 * @return Key event structure
 */
ps2_key_event_t keyboard_read_event();
