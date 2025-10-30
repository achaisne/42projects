#include "syscall.h"
#include "printk.h"
#include "libc.h"
#include "output.h"

static syscall_fn_t syscall_table[MAX_SYSCALLS];

/**
 * @brief System call: exit
 * @param frame Interrupt frame (status in EBX)
 * @return Does not return
 *
 * Note: Currently just halts the system as we don't have process management yet
 */
static int32_t sys_exit(interrupt_frame_t *frame)
{
    int32_t status = (int32_t)frame->ebx;
    printk("sys_exit called with status: %d\n", status);
    printk("System halted (process management not yet implemented)\n");

    while (1)
    {
        __asm__ volatile("cli\n\t"
                         "hlt");
    }

    return 0; // Never reached
}

/**
 * @brief System call: read
 * @param frame Interrupt frame (fd in EBX, buf in ECX, count in EDX)
 * @return Number of bytes read, or -1 on error
 *
 * Note: Stub implementation - to be completed when file system is ready
 */
static int32_t sys_read(interrupt_frame_t *frame)
{
    int32_t fd = (int32_t)frame->ebx;
    void *buf = (void *)frame->ecx;
    uint32_t count = frame->edx;

    printk("sys_read: fd=%d, buf=%p, count=%u (not implemented)\n", fd, buf, count);

    return -1; // Not implemented yet
}

/**
 * @brief System call: write
 * @param frame Interrupt frame (fd in EBX, buf in ECX, count in EDX)
 * @return Number of bytes written, or -1 on error
 *
 * Note: Currently only supports stdout (fd=1) and stderr (fd=2)
 */
static int32_t sys_write(interrupt_frame_t *frame)
{
    int32_t fd = (int32_t)frame->ebx;
    const char *buf = (const char *)frame->ecx;
    uint32_t count = frame->edx;

    // Only support stdout (1) and stderr (2) for now
    if (fd != 1 && fd != 2)
    {
        printk("sys_write: invalid fd=%d\n", fd);
        return -1;
    }

    // Write to screen using our output system
    for (uint32_t i = 0; i < count; i++)
    {
        output_write_char(buf[i]);
    }

    return (int32_t)count;
}

/**
 * @brief System call: open
 * @param frame Interrupt frame (pathname in EBX, flags in ECX, mode in EDX)
 * @return File descriptor, or -1 on error
 *
 * Note: Stub implementation - to be completed when file system is ready
 */
static int32_t sys_open(interrupt_frame_t *frame)
{
    const char *pathname = (const char *)frame->ebx;
    int32_t flags = (int32_t)frame->ecx;
    uint32_t mode = frame->edx;

    printk("sys_open: path=%s, flags=%d, mode=%u (not implemented)\n", pathname, flags, mode);

    return -1; // Not implemented yet
}

/**
 * @brief System call: close
 * @param frame Interrupt frame (fd in EBX)
 * @return 0 on success, -1 on error
 *
 * Note: Stub implementation - to be completed when file system is ready
 */
static int32_t sys_close(interrupt_frame_t *frame)
{
    int32_t fd = (int32_t)frame->ebx;

    printk("sys_close: fd=%d (not implemented)\n", fd);

    return -1; // Not implemented yet
}

/**
 * @brief Invalid system call handler
 * @param frame Interrupt frame
 * @return -1 (error)
 */
static int32_t sys_invalid(interrupt_frame_t *frame)
{
    printk("Invalid system call: %u\n", frame->eax);
    return -1;
}

/**
 * @brief Main system call handler
 * @param frame Interrupt frame containing syscall number and arguments
 */
void syscall_handler(interrupt_frame_t *frame)
{
    uint32_t syscall_num = frame->eax;

    // Validate syscall number
    if (syscall_num >= MAX_SYSCALLS || syscall_table[syscall_num] == NULL)
    {
        frame->eax = (uint32_t)sys_invalid(frame);
        return;
    }

    // Call the appropriate syscall handler
    int32_t result = syscall_table[syscall_num](frame);

    // Store result in EAX (return value register)
    frame->eax = (uint32_t)result;
}

/**
 * @brief Register a custom syscall handler
 * @param syscall_num System call number
 * @param handler Function pointer to syscall implementation
 * @return true on success, false if syscall_num is invalid
 */
bool syscall_register(uint32_t syscall_num, syscall_fn_t handler)
{
    if (syscall_num >= MAX_SYSCALLS)
    {
        return false;
    }

    syscall_table[syscall_num] = handler;
    return true;
}

/**
 * @brief Initialize the system call interface
 */
void init_syscall(void)
{
    // Initialize syscall table to NULL
    memset(syscall_table, 0, sizeof(syscall_table));

    // Register base syscall implementations
    syscall_table[SYS_EXIT] = sys_exit;
    syscall_table[SYS_READ] = sys_read;
    syscall_table[SYS_WRITE] = sys_write;
    syscall_table[SYS_OPEN] = sys_open;
    syscall_table[SYS_CLOSE] = sys_close;

    // Register the syscall handler for interrupt 0x80
    set_idt_handler(0x80, syscall_handler);

    printk("System calls initialized (INT 0x80)\n");
}
