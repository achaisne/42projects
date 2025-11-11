# KFS 5 - Processes

Let’s talk about Processes.
In computing, a process is an instance of a computer program that is being executed. It contains the program code and its current activity. Depending on the operating system (OS), a process may be made up of multiple threads of execution that execute instructions concurrently. A computer program is a passive collection of instructions, while a process is the actual execution of those instructions. Several processes may be associated with the same program; for example, opening up several instances of the same program often means more than one process is being executed. Multitasking is a method to allow multiple processes to share processors (CPUs) and other system resources.
Each CPU executes a single task at a time. However, multitasking allows each processor to switch between tasks that are being executed without having to wait for each task to finish. Depending on the operating system implementation, switches could be performed when tasks perform input/output operations, when a task indicates that it can be switched, or on hardware interrupts.
Next step in our awesome-kernel, execution.
And as you can read above, we need some structures, interface. So before we’re gettin’ all dirty working on binary, let’s code those.
As you certainly aware by now, in a UNIX kernel, processus are like a family. Not like a family-family, more like structures with relationship between them (Parents, children).
Futhermore, some data about those processes is needed:
• PID, Unique integer id to identify the process
• Father, children
• User owner
• Dedicated memory (Cf. kfs_3)
• Signals
• Sockets for inter-processus communication
Lot’s of code work on this one.

## Goals

At the end of this project, you will added the following to your kernel:
• Basic data structure for processus
• Processus interconnection, such as kinship, signals and sockets.
• Processus owner
• Rights on processus
• Helpers for the followings syscalls: fork, wait, _exit, getuid, signal, kill
• Processus interruptions
• Processus memory separation
• Multitasking

## Mandatory part

V.1 Data
You will need to implement a complete interface for processes in your kernel.
Let’s list that, point by point:
• A full structure containing data about processes. That includes:
    ◦ A PID.
    ◦ Status (Run, zombie, thread)
    ◦ Pointers to father and children
    ◦ Stack and heap of a process. (More information below)
    ◦ Currents signals (Queue list)
    ◦ Owner id (User)
• With that structure filled and dusted, you will need to implement the followings functions:
    ◦ Function to queue a signal to a processus, delivered on the next CPU tick
    ◦ Sockets communication helpers between processes
    ◦ Functions to work on the memory of a process.
    ◦ Function to copy an entire process (fork)
• On top of that, you will need to code the followings helpers, in order to prepare the syscalls:
    ◦ wait
    ◦ exit
    ◦ getuid
    ◦ signal
    ◦ kill
• All of the functions above meant to work like any UNIX system.

V.2 Memory

Some note about the process memory.
In kfs_3, you have been implementing a paging memory. Now’s the time to use it !
Set a page size, then when a process is created, assign one page to him. Kernel-side,
you will have to track the virtual memory (page of the process), and it’s position in the whole memory. This is really important for the futures syscalls about processes memory allocation.

V.3 Execution

Your kernel must handle multitasking. There are many ways to do it, you must choose solution to implement that. Try to remember that your kernel is really small at the moment, and doesn’t handle that much processes.

V.4 Testing

Since we haven’t binary execution yet, you will need to test your interface in the kernel itself. You will have to implement a function like this:

```void exec_fn(unsigned int *addr:32, unsigned int *function:32, unsigned int size);```

Note that the example above is not semantically right.
That function must load a function as a process, and execute it with other processes at run time. You will have to prove your work from that function, be creative !

V.5 Other

Implement the following:
• Functions like mmap, in order to a process to get his virtual memory.
• Link the IDT and the processes, in order to follow the futures syscalls signals.
• Create the BSS and data sectors in the process structure.