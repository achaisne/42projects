#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "process.h"

/**
 * @brief Timer frequency for scheduling (Hz)
 */
#define SCHEDULER_FREQUENCY 100

/**
 * @brief Time quantum for round-robin (in ticks)
 */
#define TIME_QUANTUM 10

/**
 * @brief Initialize the scheduler
 */
void scheduler_init(void);

/**
 * @brief Timer interrupt handler for scheduling
 */
void scheduler_tick(void);

/**
 * @brief Yield CPU to another process
 */
void scheduler_yield(void);

/**
 * @brief Block current process (sleep, wait, etc.)
 */
void scheduler_block(void);

/**
 * @brief Unblock a process
 * @param process Process to unblock
 */
void scheduler_unblock(Process *process);

/**
 * @brief Enable scheduling
 */
void scheduler_enable(void);

/**
 * @brief Disable scheduling
 */
void scheduler_disable(void);

/**
 * @brief Check if scheduler is enabled
 * @return true if enabled, false otherwise
 */
bool scheduler_is_enabled(void);
