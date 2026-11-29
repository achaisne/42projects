# KFS 1 - Grub, Boot and Screen

Objectives
At the end of this subject, you will have:
• A kernel you can boot via GRUB
• An ASM bootable base
• A basic kernel library, with basics functions and types
• Some basic code to print some stuﬀ on the screen
• A basic "Hello world" kernel
Actually, that’s not that much code. This subject is an introduction to kernel development.

Mandatory part
IV.0.1 Base
You must make a kernel, bootable with GRUB, who can write characters on screen.
In order to do that, you have to:
• Install GRUB on an virtual image
• Write an ASM boot code that handles multiboot header, and use GRUB to init and
call main function of the kernel itself.
• Write basic kernel code of the choosen language.
• Compile it with correct flags, and link it to make it bootable.
• Once all of those steps above are done, you can write some helpers like kernel types
or basic functions (strlen, strcmp, ...)
• Your work must not exceed 10 MB.
• Code the interface between your kernel and the screen.
• Display "42" on the screen.
For the link part, you must create a linker file with the GNU linker (ld). Some docs here.

IV.0.2 Makefile
Your makefile must compile all your source files with the right flags and the right com-
piler. Keep in mind that your kernel will use at least two diﬀerent languages (ASM and
whatever-you-choose), so make (<- joke) your Makefile’s rules correctly.
After compilation, all the objects must be linked together in order to create the final
Kernel binary (Cf. Linker part).

Chapter V
Other part
The following extra is intended to be useful:
• Add scroll and cursor support to your I/O interface.
• Add colors support to your I/O interface.
• Add helpers like printf / printk in order to print information / debug easily.
• Handle keyboard entries and print them.
• Handle diﬀerent screens, and keyboard shortcuts to switch easily between then.
