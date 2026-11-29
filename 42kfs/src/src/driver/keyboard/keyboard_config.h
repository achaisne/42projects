#pragma once

#include "PS2.h"

/**
 * @file keyboard_config.h
 * @brief Keyboard configuration and auto-detection
 */

/**
 * @brief Default keyboard layout configuration
 * Can be overridden at compile time with -DDEFAULT_KEYBOARD_LAYOUT=LAYOUT_xxx
 */
#ifndef DEFAULT_KEYBOARD_LAYOUT
    #ifdef __APPLE__
        #define DEFAULT_KEYBOARD_LAYOUT LAYOUT_AZERTY_MAC
    #else
        #define DEFAULT_KEYBOARD_LAYOUT LAYOUT_AZERTY
    #endif
#endif

/**
 * @brief Auto-detect and set the default keyboard layout
 * This function is called during keyboard initialization
 */
void keyboard_autodetect_layout(void);
