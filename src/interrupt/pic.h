#pragma once

#include <stdint.h>


/**
 * @brief Initialize the Programmable Interrupt Controller (PIC)
 * @param offset1 Vector offset for master PIC
 * @param offset2 Vector offset for slave PIC
 */
void init_pic(uint8_t offset1, uint8_t offset2);

/**
 * @brief Send End Of Interrupt (EOI) signal to PIC
 * @param irq Interrupt request number
 */
void pic_send_eoi(uint8_t irq);

/**
 * @brief Disable a specific IRQ line
 * @param irq Interrupt request number
 */
void pic_desable_irq(uint8_t irq);

/**
 * @brief Enable a specific IRQ line
 * @param irq Interrupt request number
 */
void pic_enable_irq(uint8_t irq);
