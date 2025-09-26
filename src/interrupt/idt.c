#include "interrupts.h"
#include "libc.h"
#include "pic.h"
#include "printk.h"

#define IDT_VECTOR_COUNT 256

typedef struct idt_entry_s
{
    uint16_t offset_low;  // handler address bits 0..15
    uint16_t selector;    // code-segment selector in GDT/LDT (usually kernel CS)
    uint8_t zero;         // must be 0 in 32-bit IDT gates
    uint8_t type_attr;    // P|DPL|S|Type (tricky, see the official doc)
    uint16_t offset_high; // handler address bits 16..31
} __attribute__((packed)) idt_entry_t;

typedef struct idt_descriptor_s
{
    uint16_t limit; // size of the idt array
    uint32_t base;  // pointer on the idt array
} __attribute__((packed)) idt_descriptor_t;

static interrupt_handler_t handlers[IDT_VECTOR_COUNT]; // pointer array on interupt function handler
extern void (*vectors[])();                            // deckared in vector.S

/**
 * @brief Load the IDT
 * @param descriptor the struct referencing the idt_descriptor_t memory space
 */
void lidt(const idt_descriptor_t *descriptor)
{
    __asm__ volatile("lidt (%0)" : : "r"(descriptor));
}

/**
 * freeze
 */
static void default_handler(interrupt_frame_t *frame)
{
    printk("Unhandled interrupt %u err=%u\n", frame->int_no, frame->err_code);
    while (1)
        __asm__ volatile("cli\n\t"
                         "hlt");
}

/**
 * @brief Handler rooter for interrupt
 * @param frame a struct representing the interrupt (error_no, vector num)
 */
void interrupt_common_handler(interrupt_frame_t *frame)
{
    if (frame->int_no < IDT_VECTOR_COUNT && handlers[frame->int_no])
        handlers[frame->int_no](frame);
    else
        default_handler(frame);
}

/**
 * @brief Set an handler function to a vector
 * @param vector the vector (offset) you want set the handle for
 * @param handler pointer in the function who will be used to manage this vector
 */
void set_idt_handler(uint8_t vector, interrupt_handler_t handler)
{
    handlers[vector] = handler;
}

/**
 * @param idt the idt entry to set
 * @param handler vector the handler will use to manage the interuption (vector[0, 255])
 * @param selector code-segment selector in GDT/LDT (usually kernel CS)
 * @param flag this part can be tricky. Its construction use a bit mask on the form P|DPL|S|Type where :
 * P present/valid
 * DPL ring code (0 kernel 3 user)
 * S system descriptor (gate or code/data segment)
 * TYPE 32-bit interrupt gate/16 bit interupt gate and more
 * To stay simple, we can fit for more purpose on :
 * 0x8E = P=1, DPL=0, S=0, TYPE=0xE : kernel interrupt gate (clears IF)
 * 0xEE = P=1, DPL=3, S=0, TYPE=0xE : user-callable interrupt gate (e.g., int 0x80)
 */
static void set_idt_gate(idt_entry_t *idt, void (*handler)(), uint16_t selector, uint8_t flags)
{
    uint32_t base = (uint32_t)handler;
    idt->offset_low = base & 0xFFFF;
    idt->selector = selector;
    idt->zero = 0;
    idt->type_attr = flags;
    idt->offset_high = (base >> 16) & 0xFFFF;
}

/**
 * @brief Initialize the interrupt, setting the interrupt descriptor table (idt)
 */
void init_idt()
{
    static idt_entry_t idt[IDT_VECTOR_COUNT];
    memset(idt, 0, sizeof(idt));
    for (unsigned int i = 0; i < IDT_VECTOR_COUNT; i++)
        handlers[i] = 0;
    for (size_t i = 0; i < IDT_VECTOR_COUNT; i++)
    {
        if (i == 0x80)
            set_idt_gate(&idt[i], vectors[i], 0x08, 0xEE);
        else
            set_idt_gate(&idt[i], vectors[i], 0x08, 0x8E);
    }
    idt_descriptor_t idt_descriptor;
    idt_descriptor.limit = sizeof(idt) - 1;
    idt_descriptor.base = (uint32_t)&idt;
    lidt(&idt_descriptor);
}
