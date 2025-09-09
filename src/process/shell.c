
#include "tty.h"    // pour NUM_TTYS, tty_current, tty_clear
#include "printk.h" // pour printk
#include "shell.h"
#include "kernel.h"
#include "libc.h"
#include "x86.h"
#include "UART.h"
#include "keyboard.h"

void shell_help(void)
{
    printk(
        "Available debug commands:\n"
        "  help                 - Show this help\n"
        "  reboot               - Reboot the machine\n"
        "  halt                 - Power halt the machine\n"
        "  clear                - Clear the screen\n"
        "  cpuid                - Show CPU vendor/family/model/features\n"
        "  print-kernel-stack   - Print the current kernel stack (for debugging purposes)\n"
        "  print-registers      - Print the current CPU registers (for debugging purposes)\n");
}

static void shell_halt(void)
{
    outw(0x604, 0x2000);
    while (1)
    {
        asm volatile("hlt");
    }
}

static void shell_clear(void)
{
    tty_clear();
}

static void shell_reboot(void)
{
    unsigned char good = 0x02;
    while (good & 0x02)
        good = inb(0x64);
    outb(0x64, 0xFE);
}

static void shell_print_cpuid()
{
    if (!has_cpuid())
        printk("CPUID not supported on this CPU\n");
    else
    {
        generals_regs_t r0, r1;
        cpuid(0, 0, &r0);
        cpuid(1, 0, &r1);

        char vendor[13];
        ((unsigned int *)vendor)[0] = r0.ebx; // 'Genu'
        ((unsigned int *)vendor)[1] = r0.edx; // 'ineI'
        ((unsigned int *)vendor)[2] = r0.ecx; // 'ntel' or other
        vendor[12] = '\0';

        unsigned int eax = r1.eax;
        unsigned int ecx = r1.ecx;
        unsigned int edx = r1.edx;

        unsigned int stepping = (eax >> 0) & 0xF;
        unsigned int model = (eax >> 4) & 0xF;
        unsigned int family = (eax >> 8) & 0xF;
        unsigned int ext_model = (eax >> 16) & 0xF;
        unsigned int ext_family = (eax >> 20) & 0xFF;
        unsigned int disp_family = family;
        unsigned int disp_model = model;
        if (family == 0xF)
            disp_family += ext_family;
        if (family == 0x6 || family == 0xF)
            disp_model += (ext_model << 4);

        int has_sse3 = (ecx & (1u << 0)) != 0;
        int has_sse = (edx & (1u << 25)) != 0;
        int has_sse2 = (edx & (1u << 26)) != 0;
        int has_pae = (edx & (1u << 6)) != 0;
        int has_apic = (edx & (1u << 9)) != 0;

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
}

static void shell_print_kernel_stack()
{
    uint32_t esp;
    asm volatile("movl %%esp, %0" : "=r"(esp));
    unsigned char *ptr = (unsigned char *)esp;
    int lines = 8;
    int bytes_per_line = 16;
    printk("Stack hexdump from ESP=%#x:\n", ptr);
    for (int l = 0; l < lines; l++)
    {
        unsigned char ascii[17];
        ascii[16] = '\0';
        printk("%08x: ", (uint32_t)(ptr + l * bytes_per_line));
        for (int i = 0; i < bytes_per_line; i++)
        {
            unsigned char val = ptr[l * bytes_per_line + i];
            printk("%02x ", val);
            ascii[i] = (val >= 32 && val <= 126) ? val : '.';
        }
        printk(" |%s|\n", ascii);
    }
}
// TODO: revoir la fonction printk pour afficher des pointeurs avec padding

static void shell_print_registers()
{
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp, esp;
    asm volatile("movl %%eax, %0" : "=r"(eax));
    asm volatile("movl %%ebx, %0" : "=r"(ebx));
    asm volatile("movl %%ecx, %0" : "=r"(ecx));
    asm volatile("movl %%edx, %0" : "=r"(edx));
    asm volatile("movl %%esi, %0" : "=r"(esi));
    asm volatile("movl %%edi, %0" : "=r"(edi));
    asm volatile("movl %%ebp, %0" : "=r"(ebp));
    asm volatile("movl %%esp, %0" : "=r"(esp));
    printk("EAX=%x EBX=%x ECX=%x EDX=%x\n", eax, ebx, ecx, edx);
    printk("ESI=%x EDI=%x EBP=%x ESP=%x\n", esi, edi, ebp, esp);
}

static void interpret(char *buf)
{
    if (!strcmp(buf, "reboot"))
        shell_reboot();
    else if (!strcmp(buf, "halt"))
        shell_halt();
    else if (!strcmp(buf, "clear"))
        shell_clear();
    else if (!strcmp(buf, "help"))
        shell_help();
    else if (!strcmp(buf, "cpuid"))
        shell_print_cpuid();
    else if (!strcmp(buf, "print-kernel-stack"))
        shell_print_kernel_stack();
    else if (!strcmp(buf, "print-registers"))
        shell_print_registers();
    else if (buf[0])
        printk("Unknown command\n");
}
#define SHELL_BUF_SIZE 75
static char shell_buffers[NUM_TTYS][SHELL_BUF_SIZE];

static void get_line() // char *buf, unsigned int buflen)
{
    char *buf = shell_buffers[tty_current()];
    // On récupère la longueur courante du buffer (utile si on revient sur un TTY déjà utilisé)
    // buf[0] = 0;
    unsigned int len = 0;
    while (buf[len] && len < SHELL_BUF_SIZE - 1)
        len++;

    while (1)
    {
        ps2_key_event_t ev = keyboard_read_event();
        // Gestion des touches spéciales (exemple : Alt+F1 à F4)
        if (ev.special && (ev.mods & 0x04)) // Alt + Fn
        {
            int screen_num = ev.special - 1; // F1=1, F2=2, ...
            if (screen_num >= 0 && screen_num < NUM_TTYS)
            {
                buf = shell_buffers[screen_num];
                tty_switch(screen_num);
                len = 0;
                while (buf[len] && len < SHELL_BUF_SIZE - 1)
                    len++;
            }
            continue;
        }

        if (ev.ascii == '\n' || ev.ascii == '\r')
        {
            buf[len] = '\0';
            printk("\n");
            break;
        }
        else if (ev.ascii == '\b' && len > 0)
        {
            len--;
            buf[len] = '\0';
            tty_backspace();
            uart_write_str("\b \b");
        }
        else if (len < SHELL_BUF_SIZE - 1 && ev.ascii >= 32 && ev.ascii < 127)
        {
            buf[len++] = ev.ascii;
            buf[len] = '\0';
            printk("%c", ev.ascii);
        }
        // Sinon, ignorer (touche non imprimable ou spéciale)
    }
}

void shell_run(void)
{
    while (1)
    {
        get_line();
        char *buf = shell_buffers[tty_current()];
        interpret(buf);
        buf[0] = 0;
        printk("%C1E42%C07> ");
    }
}
