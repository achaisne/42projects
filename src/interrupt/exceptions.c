#include "exceptions.h"
#include "idt.h"
#include "printk.h"
#include "kernel.h"

/**
 * @brief Handler for exception #0: Divide by Zero
 * @param frame Interrupt frame containing register state
 */
void exception_divide_by_zero(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Divide by Zero at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    printk("  ESI=0x%x EDI=0x%x EBP=0x%x ESP=0x%x\n", frame->esi, frame->edi, frame->ebp, frame->esp);
    kernel_panic("Divide by zero exception", true);
}

/**
 * @brief Handler for exception #13: General Protection Fault
 * @param frame Interrupt frame containing register state
 */
void exception_general_protection_fault(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] General Protection Fault at EIP=0x%x\n", frame->eip);
    printk("  Error code: 0x%x\n", frame->err_code);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    printk("  CS=0x%x DS=0x%x ES=0x%x SS=0x%x\n", frame->cs, frame->ds, frame->es, frame->ss);
    kernel_panic("General Protection Fault", true);
}

/**
 * @brief Handler for exception #14: Page Fault
 * @param frame Interrupt frame containing register state
 */
void exception_page_fault(interrupt_frame_t *frame)
{
    uint32_t faulting_address;

    // Read CR2 register to get the faulting address
    __asm__ volatile("mov %%cr2, %0" : "=r"(faulting_address));

    printk("\n[EXCEPTION] Page Fault at EIP=0x%x\n", frame->eip);
    printk("  Faulting address: 0x%x\n", faulting_address);
    printk("  Error code: 0x%x (", frame->err_code);

    // Decode error code bits
    if (!(frame->err_code & 0x1))
    {
        printk("not present");
    }
    else
    {
        printk("protection violation");
    }

    if (frame->err_code & 0x2)
    {
        printk(", write");
    }
    else
    {
        printk(", read");
    }

    if (frame->err_code & 0x4)
    {
        printk(", user mode");
    }
    else
    {
        printk(", kernel mode");
    }

    printk(")\n");

    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    printk("  ESI=0x%x EDI=0x%x EBP=0x%x ESP=0x%x\n", frame->esi, frame->edi, frame->ebp, frame->esp);

    kernel_panic("Page Fault", true);
}

/**
 * @brief Initialize exception handlers
 * @note Should be called during interrupt system initialization
 */
void init_exceptions(void)
{
    set_idt_handler(0, exception_divide_by_zero);
    set_idt_handler(13, exception_general_protection_fault);
    set_idt_handler(14, exception_page_fault);
}
