#include "exceptions.h"
#include "idt.h"
#include "printk.h"
#include "kernel.h"
#include "signal.h"
#include "../process/process.h"

/**
 * @brief Send signal to current process or panic if no process
 * @param signal Signal number to send
 * @param frame Interrupt frame
 * @param message Error message to display
 */
static void send_signal_or_panic(uint32_t signal, interrupt_frame_t *frame, const char *message)
{
    Process *current = process_current();

    if (current != NULL)
    {
        printk("[EXCEPTION] %s in process %d (%s), sending signal %d\n", message, current->pid, current->name, signal);

        // Queue signal for delivery
        if (!process_queue_signal(current, signal, frame))
        {
            printk("[EXCEPTION] Failed to queue signal, terminating process\n");
            process_exit(current, -1);
        }

        // Deliver signals immediately
        process_deliver_signals(current, frame);
    }
    else
    {
        // No process context, this is a kernel exception
        printk("[EXCEPTION] %s in kernel context\n", message);
        kernel_panic(message, true);
    }
}

/**
 * @brief Handler for exception #0: Divide by Zero
 * @param frame Interrupt frame containing register state
 */
void exception_divide_by_zero(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Divide by Zero at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    printk("  ESI=0x%x EDI=0x%x EBP=0x%x ESP=0x%x\n", frame->esi, frame->edi, frame->ebp, frame->esp);

    send_signal_or_panic(SIGFPE, frame, "Divide by zero");
}

/**
 * @brief Handler for exception #1: Debug
 * @param frame Interrupt frame containing register state
 */
void exception_debug(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Debug at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("Debug exception", false);
}

/**
 * @brief Handler for exception #2: Non-Maskable Interrupt
 * @param frame Interrupt frame containing register state
 */
void exception_nmi(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] NMI at EIP=0x%x\n", frame->eip);
    kernel_panic("Non-Maskable Interrupt", true);
}

/**
 * @brief Handler for exception #3: Breakpoint
 * @param frame Interrupt frame containing register state
 */
void exception_breakpoint(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Breakpoint at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);

    send_signal_or_panic(SIGTRAP, frame, "Breakpoint");
}

/**
 * @brief Handler for exception #4: Overflow
 * @param frame Interrupt frame containing register state
 */
void exception_overflow(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Overflow at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("Overflow exception", true);
}

/**
 * @brief Handler for exception #5: Bound Range Exceeded
 * @param frame Interrupt frame containing register state
 */
void exception_bound_range(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Bound Range Exceeded at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("Bound Range Exceeded", true);
}

/**
 * @brief Handler for exception #6: Invalid Opcode
 * @param frame Interrupt frame containing register state
 */
void exception_invalid_opcode(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Invalid Opcode at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);

    send_signal_or_panic(SIGILL, frame, "Invalid Opcode");
}

/**
 * @brief Handler for exception #7: Coprocessor Not Available
 * @param frame Interrupt frame containing register state
 */
void exception_device_not_available(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Device Not Available at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("Device Not Available", true);
}

/**
 * @brief Handler for exception #8: Double Fault
 * @param frame Interrupt frame containing register state
 */
void exception_double_fault(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Double Fault at EIP=0x%x\n", frame->eip);
    printk("  Error code: 0x%x\n", frame->err_code);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("Double Fault - System Unstable", true);
}

/**
 * @brief Handler for exception #9: Coprocessor Segment Overrun
 * @param frame Interrupt frame containing register state
 */
void exception_coprocessor_segment_overrun(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Coprocessor Segment Overrun at EIP=0x%x\n", frame->eip);
    kernel_panic("Coprocessor Segment Overrun (legacy)", true);
}

/**
 * @brief Handler for exception #10: Invalid TSS
 * @param frame Interrupt frame containing register state
 */
void exception_invalid_tss(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Invalid TSS at EIP=0x%x\n", frame->eip);
    printk("  Error code: 0x%x\n", frame->err_code);
    kernel_panic("Invalid Task State Segment", true);
}

/**
 * @brief Handler for exception #11: Segment Not Present
 * @param frame Interrupt frame containing register state
 */
void exception_segment_not_present(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Segment Not Present at EIP=0x%x\n", frame->eip);
    printk("  Error code: 0x%x\n", frame->err_code);
    kernel_panic("Segment Not Present", true);
}

/**
 * @brief Handler for exception #12: Stack Fault
 * @param frame Interrupt frame containing register state
 */
void exception_stack_fault(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Stack Fault at EIP=0x%x\n", frame->eip);
    printk("  Error code: 0x%x\n", frame->err_code);
    printk("  ESP=0x%x EBP=0x%x\n", frame->esp, frame->ebp);
    kernel_panic("Stack Fault", true);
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

    send_signal_or_panic(SIGSEGV, frame, "General Protection Fault");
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

    send_signal_or_panic(SIGSEGV, frame, "Page Fault");
}

/**
 * @brief Handler for exception #16: x87 FPU Floating-Point Error
 * @param frame Interrupt frame containing register state
 */
void exception_fpu_error(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] x87 FPU Error at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("x87 FPU Floating-Point Error", true);
}

/**
 * @brief Handler for exception #17: Alignment Check
 * @param frame Interrupt frame containing register state
 */
void exception_alignment_check(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Alignment Check at EIP=0x%x\n", frame->eip);
    printk("  Error code: 0x%x\n", frame->err_code);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("Alignment Check", true);
}

/**
 * @brief Handler for exception #18: Machine Check
 * @param frame Interrupt frame containing register state
 */
void exception_machine_check(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] Machine Check at EIP=0x%x\n", frame->eip);
    kernel_panic("Machine Check - Hardware Error", true);
}

/**
 * @brief Handler for exception #19: SIMD Floating-Point Exception
 * @param frame Interrupt frame containing register state
 */
void exception_simd_fp(interrupt_frame_t *frame)
{
    printk("\n[EXCEPTION] SIMD Floating-Point Exception at EIP=0x%x\n", frame->eip);
    printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", frame->eax, frame->ebx, frame->ecx, frame->edx);
    kernel_panic("SIMD Floating-Point Exception", true);
}

/**
 * @brief Initialize exception handlers
 * @note Should be called during interrupt system initialization
 */
void init_exceptions(void)
{
    set_idt_handler(0, exception_divide_by_zero);
    set_idt_handler(1, exception_debug);
    set_idt_handler(2, exception_nmi);
    set_idt_handler(3, exception_breakpoint);
    set_idt_handler(4, exception_overflow);
    set_idt_handler(5, exception_bound_range);
    set_idt_handler(6, exception_invalid_opcode);
    set_idt_handler(7, exception_device_not_available);
    set_idt_handler(8, exception_double_fault);
    set_idt_handler(9, exception_coprocessor_segment_overrun);
    set_idt_handler(10, exception_invalid_tss);
    set_idt_handler(11, exception_segment_not_present);
    set_idt_handler(12, exception_stack_fault);
    set_idt_handler(13, exception_general_protection_fault);
    set_idt_handler(14, exception_page_fault);
    // 15 is reserved
    set_idt_handler(16, exception_fpu_error);
    set_idt_handler(17, exception_alignment_check);
    set_idt_handler(18, exception_machine_check);
    set_idt_handler(19, exception_simd_fp);
}
