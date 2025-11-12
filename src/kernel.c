#include <stddef.h>
#include "kernel.h"
#include "memory/memory.h"
#include "driver/screen/tty.h"
#include "printk.h"
#include "keyboard.h"
#include "shell.h"
#include "UART.h"
#include "interrupt/timer.h"
#include "process/process.h"
#include "process/scheduler.h"

// Variables globales statiques
static stack_frame_t panic_stack_frames[MAX_STACK_FRAMES];
static saved_registers_t panic_registers;
static uint32_t panic_frame_count = 0;

/**
 * @brief Clean CPU registers before halt
 * @note Zeros all general-purpose registers and segment registers
 */
void clean_registers(void)
{
    __asm__ volatile("xor %%eax, %%eax\n"
                     "xor %%ebx, %%ebx\n"
                     "xor %%ecx, %%ecx\n"
                     "xor %%edx, %%edx\n"
                     "xor %%esi, %%esi\n"
                     "xor %%edi, %%edi\n"
                     :
                     :
                     : "eax", "ebx", "ecx", "edx", "esi", "edi");
}

/**
 * @brief Save current register state to memory
 * @param regs Pointer to structure to store register state
 */
void save_registers(saved_registers_t *regs)
{
    if (regs == NULL)
    {
        return;
    }

    __asm__ volatile("movl %%eax, %0" : "=r"(regs->eax));
    __asm__ volatile("movl %%ebx, %0" : "=r"(regs->ebx));
    __asm__ volatile("movl %%ecx, %0" : "=r"(regs->ecx));
    __asm__ volatile("movl %%edx, %0" : "=r"(regs->edx));
    __asm__ volatile("movl %%esi, %0" : "=r"(regs->esi));
    __asm__ volatile("movl %%edi, %0" : "=r"(regs->edi));
    __asm__ volatile("movl %%ebp, %0" : "=r"(regs->ebp));
    __asm__ volatile("movl %%esp, %0" : "=r"(regs->esp));

    uint16_t tmp_cs, tmp_ds, tmp_es, tmp_fs, tmp_gs, tmp_ss;
    __asm__ volatile("mov %%cs, %0" : "=r"(tmp_cs));
    __asm__ volatile("mov %%ds, %0" : "=r"(tmp_ds));
    __asm__ volatile("mov %%es, %0" : "=r"(tmp_es));
    __asm__ volatile("mov %%fs, %0" : "=r"(tmp_fs));
    __asm__ volatile("mov %%gs, %0" : "=r"(tmp_gs));
    __asm__ volatile("mov %%ss, %0" : "=r"(tmp_ss));
    regs->cs = tmp_cs;
    regs->ds = tmp_ds;
    regs->es = tmp_es;
    regs->fs = tmp_fs;
    regs->gs = tmp_gs;
    regs->ss = tmp_ss;

    __asm__ volatile("pushfl\n\t"
                     "popl %0"
                     : "=r"(regs->eflags));

    // EIP is the return address on stack
    uint32_t *stack_ptr = (uint32_t *)regs->esp;
    regs->eip = stack_ptr[0];
}

/**
 * @brief Save current stack trace to memory
 * @param frames Array to store stack frames
 * @param max_frames Maximum number of frames to save
 * @return Number of frames actually saved
 */
uint32_t save_stack_trace(stack_frame_t *frames, uint32_t max_frames)
{
    if (frames == NULL || max_frames == 0)
    {
        return 0;
    }

    uint32_t ebp;
    __asm__ volatile("movl %%ebp, %0" : "=r"(ebp));

    uint32_t count = 0;

    while (ebp != 0 && count < max_frames)
    {
        // Validate EBP points to valid kernel memory
        if (ebp < KERNEL_SPACE_START || ebp >= (KERNEL_SPACE_START + (10 * 1024 * 1024)))
        {
            break;
        }

        uint32_t *frame_ptr = (uint32_t *)ebp;
        uint32_t return_addr = frame_ptr[1]; // EIP at EBP+4
        uint32_t prev_ebp = frame_ptr[0];    // Previous EBP at EBP+0

        frames[count].ebp = ebp;
        frames[count].eip = return_addr;
        frames[count].esp = ebp + 8; // ESP is typically EBP + 8 (saved EBP + return addr)
        frames[count].valid = true;

        count++;
        ebp = prev_ebp;
    }

    return count;
}

/**
 * @brief Print saved stack trace
 * @param frames Array of saved stack frames
 * @param count Number of frames in array
 */
void print_stack_trace(const stack_frame_t *frames, uint32_t count)
{
    printk("\n[STACK TRACE] %d frames:\n", count);

    for (uint32_t i = 0; i < count; ++i)
    {
        if (frames[i].valid)
        {
            printk("  #%d: EIP=0x%x EBP=0x%x ESP=0x%x\n", i, frames[i].eip, frames[i].ebp, frames[i].esp);
        }
    }
}

/**
 * @brief Kernel panic handler
 * @param msg Error message
 * @param fatal true = stop kernel, false = only print
 */
void kernel_panic(const char *msg, bool fatal)
{
    printk("\n========================================\n");
    printk("[KERNEL PANIC] %s\n", msg);
    printk("========================================\n");

    if (fatal)
    {
        // Save register state
        save_registers(&panic_registers);

        printk("\n[REGISTERS]\n");
        printk("  EAX=0x%x EBX=0x%x ECX=0x%x EDX=0x%x\n", panic_registers.eax, panic_registers.ebx, panic_registers.ecx,
               panic_registers.edx);
        printk("  ESI=0x%x EDI=0x%x EBP=0x%x ESP=0x%x\n", panic_registers.esi, panic_registers.edi, panic_registers.ebp,
               panic_registers.esp);
        printk("  EIP=0x%x EFLAGS=0x%x\n", panic_registers.eip, panic_registers.eflags);
        printk("  CS=0x%x DS=0x%x ES=0x%x SS=0x%x\n", panic_registers.cs, panic_registers.ds, panic_registers.es,
               panic_registers.ss);

        // Save and print stack trace
        panic_frame_count = save_stack_trace(panic_stack_frames, MAX_STACK_FRAMES);
        print_stack_trace(panic_stack_frames, panic_frame_count);

        printk("\n[SYSTEM] Cleaning registers and halting...\n");
        printk("========================================\n\n");

        // Clean registers before halt
        clean_registers();

        // Halt the system
        __asm__ volatile("cli; hlt");

        while (1)
        {
        }
    }
}

void sandbox_test()
{
    // printk("\n[SANDBOX TEST] Testing memory allocator behavior\n");
    // printk("=================================================\n\n");

    // printk("\n[SANDBOX TEST] All tests completed\n");
    // printk("=================================================\n\n");
}

/**
 * @brief Main entry point for the kernel
 */
void kernel_main()
{
    // Initialize memory and paging FIRST (before enabling interrupts)
    // This ensures page tables are ready if an interrupt triggers a page fault
    memory_init();

    // Initialize interrupts AFTER paging is enabled
    // IDT, PIC, and exception handlers are now set up
    init_interrupt();

    // Initialize process subsystem and scheduler
    process_init();
    scheduler_init();

    timer_init(10); // 10 Hz refresh rate
    keyboard_init();
    tty_init();
    tty_switch(0);
    tty_refresh();

    sandbox_test();

    shell_run();
}
