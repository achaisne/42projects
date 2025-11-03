# KFS 3 - Memory implementation in kernel i386

## Objectives

At the end of this subject, you will have:
• A complete memory code structure, with pagination handling
• Read and Write rights on memory
• User space memory and Kernel space memory
• Physical and Virtual memory
• Code helpers for physical memory, like kmalloc, kfree, ksize, kbrk
• Code helpers for virtual memory, like vmalloc, vfree, vsize, vbrk
• Kernel Panic handling

## Flags

In order to boot your kernel without any dependencies, you must compile your code with the following flags (Adapt the flags for your language, those ones are a C++ example):
• -fno-builtin
• -fno-exception
• -fno-stack-protector
• -fno-rtti
• -nostdlib
• -nodefaultlibs
Pay attention to -nodefaultlibs and -nostdlib. Your Kernel will be compiled on a host system, yes, but cannot be linked to any existing library on that host, otherwise it will not be executed.

You cannot use an existing linker in order to link your kernel. As written above, your kernel will not boot. So, you must create a linker for your kernel.
Be carefull, you CAN use the ’ld’ binary available on your host, but you CANNOT use the .ld file of your host.

## Mandatory part

You must implement a complete, stable and functionnal memory system in your kernel.
Let’s follow this task, point by point:
• You must enable memory paging in your Kernel
• You must code a memory structure that handle paging and memory rights (Careful, you don’t have the tools yet to know who’s accessing the memory, so all of this is theoric at the moment)
• You must define Kernel and User space
• You must implement a function to create / get memory pages
• You must implement functions to allocate, free and get size of a variable.
• You must implement those functions for virtual and physical memory
• You must handle "kernel panics" (Print, stop the kernel)
• Your work should not exceed 10 MB.

Some notes:
First, about this implementation. If you remember correctly, in the first subject, i was speaking about language (Other than C) limitation, and memory integration. Now’s the time to implement it !
Secondly, about the panics. There are some times when the kernel must stop, and some times when the kernel can continue. So all panics are not fatal, make the difference.
