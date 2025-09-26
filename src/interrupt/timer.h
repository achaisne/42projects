#pragma once
#include <stdint.h>
/**
 * @brief Initialize the PIT (Programmable Interval Timer) to a given frequency (Hz)
 * @param frequency Frequency in Hz (e.g. 100)
 */
void timer_init(uint32_t frequency);
