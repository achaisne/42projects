#pragma once

#include <stdint.h>

void pic_init(uint8_t offset1, uint8_t offset2);
void pic_send_eoi(uint8_t irq);
void enable_irq(uint8_t irq);
void desable_irq(uint8_t irq);
