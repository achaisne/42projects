#include "scheduler.h"
#include "process.h"
#include "../lib/printk.h"
#include "../interrupt/timer.h"
#include "../interrupt/interrupts.h"

/**
 * @brief Scheduler enabled flag
 */
static bool scheduler_enabled = false;

/**
 * @brief Ticks counter for time quantum
 */
static uint32_t ticks_counter = 0;

void scheduler_init(void)
{
    scheduler_enabled = false;
    ticks_counter = 0;
    printk("Scheduler initialized\n");
}

void scheduler_tick(void)
{
    if (!scheduler_enabled)
    {
        return;
    }

    ticks_counter++;

    // Deliver pending signals to current process
    Process *current = process_current();
    if (current != NULL)
    {
        process_deliver_signals(current, NULL);
    }

    // Check if time quantum expired
    if (ticks_counter >= TIME_QUANTUM)
    {
        ticks_counter = 0;
        process_schedule();
    }
}

void scheduler_yield(void)
{
    if (!scheduler_enabled)
    {
        return;
    }

    ticks_counter = 0;
    process_schedule();
}

void scheduler_block(void)
{
    Process *current = process_current();
    if (current == NULL)
    {
        return;
    }

    current->state = PROCESS_BLOCKED;
    process_schedule();
}

void scheduler_unblock(Process *process)
{
    if (process == NULL)
    {
        return;
    }

    if (process->state == PROCESS_BLOCKED)
    {
        process->state = PROCESS_READY;
    }
}

void scheduler_enable(void)
{
    scheduler_enabled = true;
    printk("Scheduler enabled\n");
}

void scheduler_disable(void)
{
    scheduler_enabled = false;
    printk("Scheduler disabled\n");
}

bool scheduler_is_enabled(void)
{
    return scheduler_enabled;
}
