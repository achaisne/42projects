#include "pic.h"
#include "kernel.h"
#include "vectors_referencies.h"

#define PIC_MASTER_COMMAND 0x20                  // master pic port
#define PIC_MASTER_DATA (PIC_MASTER_COMMAND + 1) // master pic port data
#define PIC_SLAVE_COMMAND 0xA0                   // slave pic port
#define PIC_SLAVE_DATA (PIC_SLAVE_COMMAND + 1)   // slave pic port data
#define PIC_EOI 0x20                             // End Of Interrupt code
#define PIC_WRITE_4BYTE 0x01                     // I’m going to send you a 4th setup byte later
#define PIC_INIT 0x10                            // enter initialization mode
#define PIC_MASTER_SLAVE_CONNECT 0x04            // Bit 2 is 1 → “I (the master) have a slave connected on my IR2 pin.”
#define PIC_SLAVE_MASTER_CONNECT 0x02            // Value 2 → “I (the slave) am connected to the master’s line 2.”
#define PIC_8086_MODE 0x01                       // “Use 8086/88 mode,” which is the standard PC way of delivering interrupts.
#define PIC_MASK_ALL 0xFF                        // mask all interupt

/**
 * initialise Programmable Interrupt Controller
 * /!\ Avoid collisions with CPU exceptions (0–31).
 * x86 reserves vectors 0x00–0x1F for CPU exceptions (divide-by-zero, page fault, etc.).
 * @param offset1 the vector offset for master (should be 8 aligned : %8 == 0)
 * @param offset2 the vector offset for slave (should be 8 aligned : %8 == 0)
 */
void init_pic(uint8_t offset1, uint8_t offset2)
{
    outb(PIC_MASTER_COMMAND, PIC_INIT | PIC_WRITE_4BYTE);
    outb(PIC_SLAVE_COMMAND, PIC_INIT | PIC_WRITE_4BYTE);
    outb(PIC_MASTER_DATA, offset1);
    outb(PIC_SLAVE_DATA, offset2);
    outb(PIC_MASTER_DATA, PIC_MASTER_SLAVE_CONNECT);
    outb(PIC_SLAVE_DATA, PIC_SLAVE_MASTER_CONNECT);
    outb(PIC_MASTER_DATA, PIC_8086_MODE);
    outb(PIC_SLAVE_DATA, PIC_8086_MODE);
    outb(PIC_MASTER_DATA, PIC_MASK_ALL);
    outb(PIC_SLAVE_DATA, PIC_MASK_ALL);
}

/**
 * @return the irq corresponding to a vector
 */
static inline uint8_t vector_to_irq(uint8_t vector)
{
    if (vector >= IRQ_BASE_MASTER && vector < IRQ_BASE_MASTER + 8)
        return (vector - IRQ_BASE_MASTER);
    if (vector >= IRQ_BASE_SLAVE && vector < IRQ_BASE_SLAVE + 8)
        return (vector - IRQ_BASE_SLAVE + 8);
    return (-1);
}

/**
 * End Of Interrupt, akwnoledge the interupt, permeting to manage an other one.
 * If the IRQ came from the slave (IRQ ≥ 8): send EOI to slave first, then master.
 * If it came from the master (IRQ 0–7): send EOI to the master only.
 * @param irq interupt request num
 */
void pic_send_eoi(uint8_t irq)
{
    irq = vector_to_irq(irq);
    if (irq != (uint8_t)-1)
    {
        if (irq >= 8)
            outb(PIC_SLAVE_COMMAND, PIC_EOI);
        outb(PIC_MASTER_COMMAND, PIC_EOI);
    }
}

/**
 * @param irq interupt request num
 * @return the pic data port the irq come from
 */
static inline uint16_t get_pic_data_port(uint8_t irq)
{
    return (irq < 8) ? PIC_MASTER_DATA : PIC_SLAVE_DATA;
}

/**
 * enable on irq vector
 * @param irq the vector to enable
 */
void pic_desable_irq(uint8_t irq)
{
    uint16_t port = get_pic_data_port(irq);
    uint8_t value = inb(port);
    if (irq >= 8)
        irq -= 8;
    value |= (1u << irq);
    outb(port, value);
}

/**
 * disable on irq vector
 * @param irq the vector to disable
 */
void pic_enable_irq(uint8_t irq)
{
    uint16_t port = get_pic_data_port(irq);
    uint8_t value = inb(port);
    if (irq >= 8)
        irq -= 8;
    value &= ~(1u << irq);
    outb(port, value);
}
