#include "syscall.h"
#include "printk.h"
#include "libc.h"
#include "output.h"
#include "../process/process.h"
#include "../process/syscall_helpers.h"

static syscall_fn_t syscall_table[MAX_SYSCALLS];

/**
 * @brief System call: exit
 * @param frame Interrupt frame (status in EBX)
 * @return Does not return
 */
static int32_t sys_exit(interrupt_frame_t *frame)
{
    int32_t status = (int32_t)frame->ebx;
    sys_exit_helper(status);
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
 * @brief System call: fork
 * @param frame Interrupt frame
 * @return PID of child in parent, 0 in child, -1 on error
 */
static int32_t sys_fork(interrupt_frame_t *frame)
{
    (void)frame;
    return sys_fork_helper();
}

/**
 * @brief System call: wait (waitpid)
 * @param frame Interrupt frame (pid in EBX, status pointer in ECX)
 * @return PID of exited child, -1 on error
 */
static int32_t sys_wait(interrupt_frame_t *frame)
{
    int32_t pid = (int32_t)frame->ebx;
    int32_t *status = (int32_t *)frame->ecx;
    return sys_wait_helper(pid, status);
}

/**
 * @brief System call: getpid
 * @param frame Interrupt frame
 * @return Current process PID
 */
static int32_t sys_getpid(interrupt_frame_t *frame)
{
    (void)frame;
    return sys_getpid_helper();
}

/**
 * @brief System call: getppid
 * @param frame Interrupt frame
 * @return Parent process PID
 */
static int32_t sys_getppid(interrupt_frame_t *frame)
{
    (void)frame;
    return sys_getppid_helper();
}

/**
 * @brief System call: getuid
 * @param frame Interrupt frame
 * @return User ID
 */
static int32_t sys_getuid(interrupt_frame_t *frame)
{
    (void)frame;
    return (int32_t)sys_getuid_helper();
}

/**
 * @brief System call: kill
 * @param frame Interrupt frame (pid in EBX, signal in ECX)
 * @return 0 on success, -1 on error
 */
static int32_t sys_kill(interrupt_frame_t *frame)
{
    int32_t pid = (int32_t)frame->ebx;
    uint32_t sig = frame->ecx;
    return sys_kill_helper(pid, sig);
}

/**
 * @brief System call: signal
 * @param frame Interrupt frame (signum in EBX, handler in ECX)
 * @return 0 on success, -1 on error
 */
static int32_t sys_signal(interrupt_frame_t *frame)
{
    uint32_t signum = frame->ebx;
    signal_handler_t handler = (signal_handler_t)frame->ecx;
    return sys_signal_helper(signum, handler);
}

/**
 * @brief System call: sbrk
 * @param frame Interrupt frame (increment in EBX)
 * @return Previous break on success, -1 on error
 */
static int32_t sys_sbrk(interrupt_frame_t *frame)
{
    int32_t increment = (int32_t)frame->ebx;
    void *result = sys_sbrk_helper(increment);
    return (int32_t)result;
}

/**
 * @brief System call: brk
 * @param frame Interrupt frame (addr in EBX)
 * @return 0 on success, -1 on error
 */
static int32_t sys_brk(interrupt_frame_t *frame)
{
    void *addr = (void *)frame->ebx;

    // For now, brk uses sbrk internally
    Process *current = process_current();
    if (current == NULL)
    {
        return -1;
    }

    uint32_t current_break = current->memory.heap_break;
    int32_t increment = (int32_t)((uint32_t)addr - current_break);

    void *result = sys_sbrk_helper(increment);
    return (result == (void *)-1) ? -1 : 0;
}

/**
 * @brief System call: mmap
 * @param frame Interrupt frame (addr in EBX, length in ECX, prot in EDX, flags in ESI)
 * @return Mapped address on success, -1 on error
 */
static int32_t sys_mmap(interrupt_frame_t *frame)
{
    void *addr = (void *)frame->ebx;
    uint32_t length = frame->ecx;
    int32_t prot = (int32_t)frame->edx;
    int32_t flags = (int32_t)frame->esi;

    void *result = sys_mmap_helper(addr, length, prot, flags);
    return (int32_t)result;
}

/**
 * @brief System call: munmap
 * @param frame Interrupt frame (addr in EBX, length in ECX)
 * @return 0 on success, -1 on error
 */
static int32_t sys_munmap(interrupt_frame_t *frame)
{
    void *addr = (void *)frame->ebx;
    uint32_t length = frame->ecx;
    return sys_munmap_helper(addr, length);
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
    syscall_table[SYS_FORK] = sys_fork;
    syscall_table[SYS_READ] = sys_read;
    syscall_table[SYS_WRITE] = sys_write;
    syscall_table[SYS_OPEN] = sys_open;
    syscall_table[SYS_CLOSE] = sys_close;
    syscall_table[SYS_WAIT] = sys_wait;
    syscall_table[SYS_GETPID] = sys_getpid;
    syscall_table[SYS_GETUID] = sys_getuid;
    syscall_table[SYS_KILL] = sys_kill;
    syscall_table[SYS_SIGNAL] = sys_signal;
    syscall_table[SYS_BRK] = sys_brk;
    syscall_table[SYS_GETPPID] = sys_getppid;
    syscall_table[SYS_SBRK] = sys_sbrk;
    syscall_table[SYS_MMAP] = sys_mmap;
    syscall_table[SYS_MUNMAP] = sys_munmap;

    // Register the syscall handler for interrupt 0x80
    set_idt_handler(0x80, syscall_handler);

    printk("System calls initialized (INT 0x80)\n");
    printk("  Registered syscalls: exit, fork, read, write, open, close, wait\n");
    printk("  getpid, getuid, kill, signal, brk, sbrk, mmap, munmap, getppid\n");
}
