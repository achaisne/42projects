
#include "shell.h"
#include "tty.h"
#include "kernel.h"
#include "libc.h"
#include "printk.h"
#include "serial.h"

void shell_help(void)
{
    printk(
        "Available debug commands:\n"
        "  help       - Show this help\n"
        "  reboot     - Reboot the machine\n"
        "  off        - Power off the machine\n");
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

void shell_run(void)
{
    char buf[75];
    while (1)
    {
        printk("kfs> ");
        int len = 0;
        char c;
        while (1)
        {
            c = kernel_getchar();
            if (c == 0)
                continue;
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
                serial_write_str("\b \b");
            }
            else if (c == 27)
            {
                /* ignore ESC séquences */
            }
            else if (len < (int)sizeof(buf) - 1 && c >= 32 && c < 127)
            {
                buf[len++] = c;
                buf[len] = '\0';
                printk("%c", c);
            }
        }
        if (!strcmp(buf, "reboot"))
            shell_reboot();
        else if (!strcmp(buf, "off"))
            shell_off();
        else if (!strcmp(buf, "help"))
            shell_help();
        else if (buf[0])
            printk("Unknown command\n");
    }
}
