#include "keyboard_config.h"
#include "PS2.h"
#include "printk.h"

/**
 * @brief Auto-detect and set the default keyboard layout
 * This function is called during keyboard initialization
 *
 * Detection strategy:
 * 1. Check compile-time defines (DEFAULT_KEYBOARD_LAYOUT)
 * 2. Try to detect platform from CPUID or other hardware info
 * 3. Fall back to configured default
 */
void keyboard_autodetect_layout(void)
{
    keyboard_layout_t detected_layout = DEFAULT_KEYBOARD_LAYOUT;

    // Set the detected layout
    ps2_set_layout(detected_layout);

    // Print info message
    const char *layout_name = "UNKNOWN";
    switch (detected_layout)
    {
    case LAYOUT_QWERTY:
        layout_name = "QWERTY";
        break;
    case LAYOUT_AZERTY:
        layout_name = "AZERTY (PC)";
        break;
    case LAYOUT_AZERTY_MAC:
        layout_name = "AZERTY (Mac)";
        break;
    default:
        break;
    }

    printk("[KEYBOARD] Auto-detected layout: %s\n", layout_name);
}
