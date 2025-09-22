#pragma once

#include <stdint.h>

typedef struct interrupt_frame_s
{
    uint32_t int_no; // basicly the vector num
    uint32_t err_code; // an insight on the error (0 if not available)
} interrupt_frame_t;

typedef void (*interrupt_handler_t)(interrupt_frame_t *frame);

void init_idt(void);
void set_idt_handler(uint8_t vector, interrupt_handler_t handler);
