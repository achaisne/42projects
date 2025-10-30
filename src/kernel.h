/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>

#include "x86.h"
#include "interrupts.h"

/**
 * @brief Aligns x up to the next multiple of align
 */
#define ALIGN_UP(x, align) (((x) + ((align) - 1)) & ~((align) - 1)) ///< Aligns x up to the next multiple of align

/**
 * @brief Maximum stack frames to save during panic
 */
#define MAX_STACK_FRAMES 32

/**
 * @brief Saved stack frame structure
 */
typedef struct stack_frame_s
{
    uint32_t ebp;     ///< Base pointer
    uint32_t eip;     ///< Instruction pointer (return address)
    uint32_t esp;     ///< Stack pointer
    bool valid;       ///< true if frame is valid
} stack_frame_t;

/**
 * @brief Saved register state structure
 */
typedef struct saved_registers_s
{
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t ebp;
    uint32_t esp;
    uint32_t eip;
    uint32_t eflags;
    uint32_t cs;
    uint32_t ds;
    uint32_t es;
    uint32_t fs;
    uint32_t gs;
    uint32_t ss;
} saved_registers_t;

/**
 * @brief Clean CPU registers before halt
 * @note Zeros all general-purpose registers and segment registers
 */
void clean_registers(void);

/**
 * @brief Save current stack trace to memory
 * @param frames Array to store stack frames
 * @param max_frames Maximum number of frames to save
 * @return Number of frames actually saved
 */
uint32_t save_stack_trace(stack_frame_t *frames, uint32_t max_frames);

/**
 * @brief Save current register state to memory
 * @param regs Pointer to structure to store register state
 */
void save_registers(saved_registers_t *regs);

/**
 * @brief Print saved stack trace
 * @param frames Array of saved stack frames
 * @param count Number of frames in array
 */
void print_stack_trace(const stack_frame_t *frames, uint32_t count);

/**
 * @brief Kernel panic handler
 * @param msg Error message
 * @param fatal true = stop kernel, false = only print
 */
void kernel_panic(const char *msg, bool fatal);
