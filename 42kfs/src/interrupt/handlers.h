#pragma once

#include "idt.h"

/**
 * @brief Timer interrupt handler (IRQ0)
 */
void timer_interrupt_handler(interrupt_frame_t *frame);