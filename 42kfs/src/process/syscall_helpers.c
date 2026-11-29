#include "syscall_helpers.h"
#include "process.h"
#include "../lib/printk.h"
#include "../interrupt/signal.h"

int32_t sys_fork_helper(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return -1;
    }

    Process *child = process_fork(current);
    if (child == NULL)
    {
        return -1;
    }

    // Parent returns child PID, child returns 0
    return child->pid;
}

int32_t sys_wait_helper(int32_t pid, int32_t *status)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return -1;
    }

    int32_t exit_code = 0;
    int32_t result = process_wait(current, pid, &exit_code);

    if (result != -1 && status != NULL)
    {
        *status = exit_code;
    }

    return result;
}

void sys_exit_helper(int32_t status)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return;
    }

    process_exit(current, status);

    // Never returns
    while (true)
    {
        __asm__ volatile("hlt");
    }
}

uint32_t sys_getuid_helper(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return 0;
    }

    return process_getuid(current);
}

int32_t sys_signal_helper(uint32_t signum, signal_handler_t handler)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return -1;
    }

    if (!process_set_signal_handler(current, signum, handler))
    {
        return -1;
    }

    return 0;
}

int32_t sys_kill_helper(int32_t pid, uint32_t sig)
{
    return process_kill(pid, sig);
}

int32_t sys_getpid_helper(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return -1;
    }

    return current->pid;
}

int32_t sys_getppid_helper(void)
{
    Process *current = process_current();
    if (current == NULL || current->parent == NULL)
    {
        return -1;
    }

    return current->parent->pid;
}

void *sys_sbrk_helper(int32_t increment)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return (void *)-1;
    }

    uint32_t old_break = current->memory.heap_break;

    if (increment == 0)
    {
        // Return current break
        return (void *)old_break;
    }

    if (increment > 0)
    {
        // Allocate more memory
        uint32_t size = (uint32_t)increment;
        void *result = process_mmap(current, size);
        if (result == NULL)
        {
            return (void *)-1;
        }
        return (void *)old_break;
    }
    else
    {
        // Deallocate memory (not implemented yet)
        return (void *)-1;
    }
}

void *sys_mmap_helper(void *addr, uint32_t length, int32_t prot, int32_t flags)
{
    (void)addr;
    (void)prot;
    (void)flags;

    Process *current = process_current();
    if (current == NULL)
    {
        return (void *)-1;
    }

    // Simplified mmap (ignore addr, prot, flags for now)
    return process_mmap(current, length);
}

int32_t sys_munmap_helper(void *addr, uint32_t length)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return -1;
    }

    return process_munmap(current, addr, length);
}
