#include "tty.h"
#include "printk.h"
#include "PS2.h"
#include "shell.h"
#include "UART.h"

void kernel_main(void)
{
    uart_init();
    tty_init();
    // printk("%C1E%s %d! (%x)%C07\n", "Hello", 42, 42);
    tty_switch(0);

    shell_run();
}
