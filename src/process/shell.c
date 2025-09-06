
#include "shell.h"
#include "tty.h"
#include "kernel.h"
#include "libc.h"
#include "printk.h"
#include "x86.h"
#include "UART.h"
#include "keyboard.h"

void shell_help(void)
{
    printk(
        "Available debug commands:\n"
        "  help       - Show this help\n"
        "  reboot     - Reboot the machine\n"
        "  off        - Power off the machine\n"
        "  cpuid      - Show CPU vendor/family/model/features\n");
}

static void shell_off(void)
{
    // ACPI off pour QEMU/Bochs (write word)
    outw(0x604, 0x2000);
    // Boucle infinie si jamais l'ACPI échoue
    while (1)
    {
        asm volatile("hlt");
    }
}

static void shell_reboot(void)
{
    // Redémarrage via le contrôleur clavier (méthode classique x86)
    unsigned char good = 0x02;
    while (good & 0x02)
        good = inb(0x64);
    outb(0x64, 0xFE);
}

static void shell_print_cpuid()
{
    if (!has_cpuid())
    {
        printk("CPUID not supported on this CPU\n");
    }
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

static void interpret(char *buf)
{
    if (!strcmp(buf, "reboot"))
        shell_reboot();
    else if (!strcmp(buf, "off"))
        shell_off();
    else if (!strcmp(buf, "help"))
        shell_help();
    else if (!strcmp(buf, "cpuid"))
        shell_print_cpuid();
    else if (buf[0])
        printk("Unknown command\n");
}

static void get_line(char *buf, unsigned int buflen)
{
    unsigned int len = 0;
    char ignored[] = {27};
    char c;
    while (1)
    {
        c = kernel_getchar();
        if (!is_in_char(c, ignored, sizeof(ignored)))
        {
            if (c == '\n' || c == '\r')
            {
                buf[len] = '\0';
                printk("\n");
                break;
            }
            else if (c == '\b' && len > 0)
            {
                len--;
                buf[len] = '\0';
                tty_backspace();
                uart_write_str("\b \b");
            }
            else if (len < buflen - 1 && c >= 32 && c < 127)
            {
                buf[len++] = c;
                buf[len] = '\0';
                printk("%c", c);
            }
        }
    }
}

void shell_run(void)
{
    char buf[75];
    while (1)
    {
        printk("kfs> ");
        get_line(buf, sizeof(buf));
        interpret(buf);
    }
}
