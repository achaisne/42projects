#include "input.h"
#include "driver/keyboard/PS2.h"
#include "architecture/x86.h"
#include "driver/screen/tty.h"
#include "lib/printk.h"
#include "memory/memory_allocator_test.h"
#include "test_suite.h"
#include "process/process_test.h"
#include "process/ipc_test.h"
#include "interrupts/test_exception_signals.h"
#include <string.h>

static void interpret(uint8_t *buf);

#define SHELL_BUF_SIZE 75
static uint8_t shell_buffers[NUM_TTYS][SHELL_BUF_SIZE];

/**
 * @brief Run the interactive shell loop
 */
void shell_run()
{
    while (1)
    {
        uint8_t *buf = shell_buffers[tty_current()];
        input_read_line(buf, SHELL_BUF_SIZE);
        interpret(buf);
        buf[0] = 0;
        printk("%C1E42%C07> ");
    }
}

void shell_help()
{
    printk("Available debug commands:\n"
           "  help               - Show this help\n"
           "  reboot             - Reboot the machine\n"
           "  halt               - Power halt the machine\n"
           "  clear              - Clear the screen\n"
           "  cpuid              - Show CPU vendor/family/model/features\n"
           "  print-kernel-stack - Print the current kernel stack\n"
           "  print-registers    - Print the current CPU registers\n"
           "  layout <name>      - Change keyboard layout (qwerty|azerty|azerty-mac)\n"
           "\n"
           "Test Commands:\n"
           "  test-list          - List all available test suites\n"
           "  test-all           - Run ALL kernel tests\n"
           "  test-gdt           - Test GDT structure and segmentation\n"
           "  test-stack         - Test stack integrity and frame chain\n"
           "  test-memory        - Test physical/virtual memory\n"
           "  test-alloc         - Test kmalloc/vmalloc allocators\n"
           "  test-interrupts    - Test IRQ handling and signals\n"
           "  test-exceptions    - Test CPU exception handling\n"
           "  test-syscalls      - Test system call infrastructure\n"
           "  test-exc-signals   - Test exception to signal integration\n"
           "  test-processes     - Test process management\n"
           "  test-scheduler     - Test scheduler and multitasking\n"
           "  test-ipc           - Test IPC (socket communication helpers)\n");
}

/**
 * @brief Halt the machine by sending the ACPI halt command and executing hlt in a loop.
 */
static void shell_halt()
{
    outw(0x604, 0x2000);
    while (1)
    {
        __asm__ volatile("hlt");
    }
}

/**
 * @brief Clear the current TTY screen.
 */
static void shell_clear()
{
    tty_clear();
}

/**
 * @brief Reboot the machine using the keyboard controller.
 */
static void shell_reboot()
{
    uint8_t good = 0x02;
    while (good & 0x02)
    {
        good = inb(0x64);
    }
    outb(0x64, 0xFE);
}

/**
 * @brief Print CPU vendor, family, model and supported features using CPUID instruction.
 */
static void shell_print_cpuid()
{
    if (!has_cpuid())
    {
        printk("CPUID not supported on this CPU\n");
        return;
    }
    generals_regs_t r0;
    generals_regs_t r1;
    char vendor[13];

    cpuid(0, 0, &r0);
    cpuid(1, 0, &r1);

    ((uint32_t *)vendor)[0] = r0.ebx; // 'Genu'
    ((uint32_t *)vendor)[1] = r0.edx; // 'ineI'
    ((uint32_t *)vendor)[2] = r0.ecx; // 'ntel' or other
    vendor[12] = '\0';

    uint32_t eax = r1.eax;
    uint32_t ecx = r1.ecx;
    uint32_t edx = r1.edx;

    uint32_t stepping = (eax >> 0) & 0xF;
    uint32_t model = (eax >> 4) & 0xF;
    uint32_t family = (eax >> 8) & 0xF;
    uint32_t ext_model = (eax >> 16) & 0xF;
    uint32_t ext_family = (eax >> 20) & 0xFF;
    uint32_t disp_family = family;
    uint32_t disp_model = model;
    if (family == 0xF)
        disp_family += ext_family;
    if (family == 0x6 || family == 0xF)
        disp_model += (ext_model << 4);

    bool has_sse3 = (ecx & (1u << 0)) != 0;
    bool has_sse = (edx & (1u << 25)) != 0;
    bool has_sse2 = (edx & (1u << 26)) != 0;
    bool has_pae = (edx & (1u << 6)) != 0;
    bool has_apic = (edx & (1u << 9)) != 0;

    printk("Vendor: %s\n", vendor);
    printk("Family: %d  Model: %d  Stepping: %d\n", disp_family, disp_model, stepping);
    printk("Features:");
    if (has_sse3)
        printk(" SSE3");
    if (has_sse)
        printk(" SSE");
    if (has_sse2)
        printk(" SSE2");
    if (has_pae)
        printk(" PAE");
    if (has_apic)
        printk(" APIC");
    printk("\n");
}

/**
 * @brief Print a hexdump of the current kernel stack from ESP.
 */
static void shell_print_kernel_stack()
{
    uint32_t esp;

    __asm__ volatile("movl %%esp, %0" : "=r"(esp));
    uint8_t *ptr = (uint8_t *)esp;
    int32_t lines = 8;
    int32_t bytes_per_line = 16;
    printk("Stack hexdump from ESP=%#x:\n", ptr);
    for (int32_t l = 0; l < lines; l++)
    {
        uint8_t ascii[17];
        ascii[16] = '\0';
        printk("%08x: ", (uint32_t)(ptr + l * bytes_per_line));
        for (int32_t i = 0; i < bytes_per_line; i++)
        {
            uint8_t val = ptr[l * bytes_per_line + i];
            printk("%02x ", val);
            ascii[i] = (val >= 32 && val <= 126) ? val : '.';
        }
        printk(" |%s|\n", ascii);
    }
}

/**
 * @brief Print the current values of general-purpose CPU registers.
 */
static void shell_print_registers()
{
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp, esp;
    __asm__ volatile("movl %%eax, %0" : "=r"(eax));
    __asm__ volatile("movl %%ebx, %0" : "=r"(ebx));
    __asm__ volatile("movl %%ecx, %0" : "=r"(ecx));
    __asm__ volatile("movl %%edx, %0" : "=r"(edx));
    __asm__ volatile("movl %%esi, %0" : "=r"(esi));
    __asm__ volatile("movl %%edi, %0" : "=r"(edi));
    __asm__ volatile("movl %%ebp, %0" : "=r"(ebp));
    __asm__ volatile("movl %%esp, %0" : "=r"(esp));
    printk("EAX=%x EBX=%x ECX=%x EDX=%x\n", eax, ebx, ecx, edx);
    printk("ESI=%x EDI=%x EBP=%x ESP=%x\n", esi, edi, ebp, esp);
}

/**
 * @brief Interpret and execute a shell command from the input buffer.
 * @param buf Buffer containing the command string.
 */
static void interpret(uint8_t *buf)
{
    if (!strcmp((const char *)buf, "reboot"))
    {
        shell_reboot();
    }
    else if (!strcmp((const char *)buf, "halt"))
    {
        shell_halt();
    }
    else if (!strcmp((const char *)buf, "clear"))
    {
        shell_clear();
    }
    else if (!strcmp((const char *)buf, "help"))
    {
        shell_help();
    }
    else if (!strcmp((const char *)buf, "cpuid"))
    {
        shell_print_cpuid();
    }
    else if (!strcmp((const char *)buf, "print-kernel-stack"))
    {
        shell_print_kernel_stack();
    }
    else if (!strcmp((const char *)buf, "print-registers"))
    {
        shell_print_registers();
    }
    else if (!strcmp((const char *)buf, "test-alloc"))
    {
        memory_allocator_test_run();
    }
    else if (!strcmp((const char *)buf, "test-list"))
    {
        test_list_suites();
    }
    else if (!strcmp((const char *)buf, "test-all"))
    {
        test_all();
    }
    else if (!strcmp((const char *)buf, "test-gdt"))
    {
        test_gdt();
    }
    else if (!strcmp((const char *)buf, "test-stack"))
    {
        test_stack();
    }
    else if (!strcmp((const char *)buf, "test-memory"))
    {
        run_memory_tests();
    }
    else if (!strcmp((const char *)buf, "test-interrupts"))
    {
        test_signal_system();
    }
    else if (!strcmp((const char *)buf, "test-exceptions"))
    {
        test_exceptions();
    }
    else if (!strcmp((const char *)buf, "test-syscalls"))
    {
        test_syscalls();
    }
    else if (!strcmp((const char *)buf, "test-exc-signals"))
    {
        test_exception_signals();
    }
    else if (!strcmp((const char *)buf, "test-processes"))
    {
        test_processes();
    }
    else if (!strcmp((const char *)buf, "test-scheduler"))
    {
        test_scheduler();
    }
    else if (!strcmp((const char *)buf, "test-ipc"))
    {
        test_ipc();
    }
    else if (!strncmp((const char *)buf, "layout", 6))
    {
        /* parse argument after 'layout' */
        char *arg = (char *)buf + 6;
        while (*arg == ' ')
            arg++;
        if (!strcmp(arg, "qwerty"))
        {
            input_flush();
            ps2_set_layout(LAYOUT_QWERTY);
            printk("Layout set to QWERTY\n");
        }
        else if (!strcmp(arg, "azerty"))
        {
            input_flush();
            ps2_set_layout(LAYOUT_AZERTY);
            printk("Layout set to AZERTY (PC)\n");
        }
        else if (!strcmp(arg, "azerty-mac") || !strcmp(arg, "azerty_mac") || !strcmp(arg, "azerty-mac-fr"))
        {
            input_flush();
            ps2_set_layout(LAYOUT_AZERTY_MAC);
            printk("Layout set to AZERTY (Mac)\n");
        }
        else
        {
            printk("Usage: layout qwerty|azerty|azerty-mac\n");
        }
    }
    else if (buf[0])
    {
        printk("Unknown command\n");
    }
}
#if 0
/*
 * NOTE: This shell is currently launched directly by the kernel.
 * It is intended to be migrated to user space as a user application
 * once process management (fork/exec) is implemented.
 * All dependencies on kernel functions will be refactored accordingly.
 */
#endif
/**
 * Get a line of input from the user, handling backspaces and special keys.
 * The line is stored in the buffer corresponding to the current TTY.
 * The function returns when the user presses Enter.
 */
// ...existing code...
