# KFS 2 - GDT and Stack

Objectives
In this subject, you will have to create, fill and link a Global Descriptor Table into
your Kernel.
Yup, that’s it. Not so much, eh ?
Actually, you will have to understand how "memory" really works in a system, how the
Stack and RAM works, how to use it, how to fill it and how to link it with the BIOS.
Yeah, the BIOS. Thanks to GRUB, it will help you a lot !
Good thing you already installed it.

Mandatory part
Let’s sum this up:
• You must create a Global Descriptor Table.
• Your GDT must contain:
◦ Kernel Code
◦ Kernel Data
◦ Kernel stack
◦ User code
◦ User data
◦ User stack
◦ Your work should not exceed 10 MB.
• You must declare your GDT to the BIOS.
• The GDT must be set at address 0x00000800.
When this is done, you have to code a tool to print the kernel stack, in a human-friendly
way. (Tip: If you haven’t made a printk yet, now is a good time !)

Other part
Assuming your keyboard work correctly in your Kernel, and you able to catch an entry,
let’s code a Shell !
Not a POSIX Shell, just a minimalistic shell with a few commands, for debugging purposes.
For example, you could implement the print-kernel-stack-thing in this shell, and some other things like reboot, halt and such.
