#pragma once

#include "idt.h"
#include "pic.h"

/**
 * @brief Initialize all interrupt handling (IDT, PIC, etc.)
 */
void init_interrupt();