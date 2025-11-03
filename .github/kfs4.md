# KFS 4 - Interrupts

INT_NUM Short Description
0x00 Division by Zero
0x01 Debugger
0x02 NMI
0x03 Breakpoint
0x04 Overflow
0x05 Bounds
0x06 Invalid Opcode
0x07 Coprocessor not available
0x08 Double fault
0x09 Coprocessor Segment Overrun (386 or earlier only)
0x0A Invalid Task State Segment
0x0B Segment not present
0x0C Stack Fault
0x0D General protection fault
0x0E Page fault
0x0F reserved
0x10 Math Fault
0x11 Alignment Check
0x12 Machine Check
0x13 SIMD Floating-Point Exception

GOALS

Objectives
Once you’re done with this project, you will have a complete interface to handle inter-
ruptions. It goes like that:
• Hardware Interrupts
• Software Interrupts
• A Interrupts Descriptor Table
• Sigal handling and scheduling
• Global Panic Fault handling
Something above all, you will have to code proper panic & exiting system commands,
which include:
• Registers cleaning
• Stack saving

You will have to implement the following:
• Create an Interrupts Descriptor Table, fill it and register it
• A signal-callback system on your Kernel API
• An interface to schedule signals
• An interface to clean registers before a panic / halt
• An interface to save the stack before a panic
When you’re done with all of that, you’ll have to implement a IDT keyboard handling
system.

Bonus part:
• It has not been said, but syscalls are also handled by the IDT. You can’t implement them now (No processus / Execution), but a good start could be coding the base functions for it, it could save you some work.
• Add some features to the keyboard handler, for example multi layout (qwerty, azerty)
• base functions like get_line (just like read: waits for characters and return them when \n is pressed).
