#include "pic.h"
#include "kernel.h"
#include "vectors_references.h"

#define PIC_MASTER_COMMAND 0x20                  ///< Master PIC command port
#define PIC_MASTER_DATA (PIC_MASTER_COMMAND + 1) ///< Master PIC data port
#define PIC_SLAVE_COMMAND 0xA0                   ///< Slave PIC command port
#define PIC_SLAVE_DATA (PIC_SLAVE_COMMAND + 1)   ///< Slave PIC data port
#define PIC_EOI 0x20                             ///< End Of Interrupt code
#define PIC_WRITE_4BYTE 0x01                     ///< Send 4th setup byte later
#define PIC_INIT 0x10                            ///< Enter initialization mode
#define PIC_MASTER_SLAVE_CONNECT 0x04            ///< Master has slave on IR2
#define PIC_SLAVE_MASTER_CONNECT 0x02            ///< Slave connected to master line 2
#define PIC_8086_MODE 0x01                       ///< Use 8086/88 mode for interrupts
#define PIC_MASK_ALL 0xFF                        ///< Mask all interrupts

/**
 * @brief Initialize Programmable Interrupt Controller
 * @param offset1 Vector offset for master PIC (should be 8-aligned: %8 == 0)
 * @param offset2 Vector offset for slave PIC (should be 8-aligned: %8 == 0)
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

    // Enable IRQ0 (timer) so periodic refresh can occur
    pic_enable_irq(0);
}

/**
 * @brief Convert vector number to IRQ number
 * @param vector Interrupt vector number
 * @return IRQ number corresponding to the vector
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
 * @brief Send End Of Interrupt (EOI) signal to PIC
 * @param irq Interrupt request number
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
 * @brief Get the PIC data port for a given IRQ
 * @param irq Interrupt request number
 * @return PIC data port address (master or slave)
 */
static inline uint16_t get_pic_data_port(uint8_t irq)
{
    return (irq < 8) ? PIC_MASTER_DATA : PIC_SLAVE_DATA;
}

/**
 * @brief Disable a specific IRQ line
 * @param irq Interrupt request number
 */
void pic_disable_irq(uint8_t irq)
{
    uint16_t port = get_pic_data_port(irq);
    uint8_t value = inb(port);
    if (irq >= 8)
        irq -= 8;
    value |= (1u << irq);
    outb(port, value);
}

/**
 * @brief Enable a specific IRQ line
 * @param irq Interrupt request number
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
