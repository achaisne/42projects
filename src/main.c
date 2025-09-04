#include "tty.h"
#include "printk.h"
#include "keyboard.h"
#include "shell.h"
#include "serial.h"

void main(void)
{
    serial_init();
    tty_init();
    tty_switch(0);
    printk("%C1E%s %d! (%x)%C07\n", "Hello", 42, 42);

    shell_run();
}
