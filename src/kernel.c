#include "tty.h"
#include "printk.h"
#include "PS2.h"
#include "shell.h"
#include "UART.h"

void kernel_main(void)
{
    uart_init();
    tty_init();
    tty_switch(0);
    printk("%C1E%s %d! (%x)%C07\n", "Hello", 42, 42);

    shell_run();
}
