#include "stack_test.h"
#include "lib/printk.h"
#include <stddef.h>
#include <stdbool.h>

/**
 * @brief Get current ESP value
 */
static inline uint32_t get_esp(void)
{
    uint32_t esp;
    __asm__ volatile("mov %%esp, %0" : "=r"(esp));
    return esp;
}

/**
 * @brief Get current EBP value
 */
static inline uint32_t get_ebp(void)
{
    uint32_t ebp;
    __asm__ volatile("mov %%ebp, %0" : "=r"(ebp));
    return ebp;
}

/**
 * @brief Test stack alignment
 */
void test_stack_alignment(void)
{
    printk("\n--- Stack Alignment Test ---\n");

    uint32_t esp = get_esp();
    uint32_t ebp = get_ebp();

    printk("ESP: 0x%08x\n", esp);
    printk("EBP: 0x%08x\n", ebp);

    bool esp_aligned_4 = (esp % 4) == 0;
    bool esp_aligned_16 = (esp % 16) == 0;
    bool ebp_aligned_4 = (ebp % 4) == 0;

    printk("ESP aligned to 4 bytes: %s\n", esp_aligned_4 ? "YES" : "NO");
    printk("ESP aligned to 16 bytes: %s\n", esp_aligned_16 ? "YES" : "NO");
    printk("EBP aligned to 4 bytes: %s\n", ebp_aligned_4 ? "YES" : "NO");

    if (esp_aligned_4 && ebp_aligned_4)
    {
        printk("[PASS] Stack is properly aligned\n");
    }
    else
    {
        printk("[FAIL] Stack alignment issue detected\n");
    }
}

/**
 * @brief Test stack growth direction (should grow downward)
 */
void test_stack_growth(void)
{
    printk("\n--- Stack Growth Test ---\n");

    uint32_t esp_before = get_esp();
    uint32_t local_var = 0x12345678;
    uint32_t esp_after = get_esp();

    (void)local_var;

    printk("ESP before local variable: 0x%08x\n", esp_before);
    printk("ESP after local variable:  0x%08x\n", esp_after);
    printk("Address of local variable: 0x%08x\n", (uint32_t)&local_var);

    if (esp_after < esp_before)
    {
        printk("[PASS] Stack grows downward (as expected on x86)\n");
        printk("       Stack grew by %d bytes\n", esp_before - esp_after);
    }
    else if (esp_after == esp_before)
    {
        printk("[INFO] Stack pointer unchanged (compiler optimization)\n");
    }
    else
    {
        printk("[FAIL] Stack appears to grow upward (unexpected!)\n");
    }
}

/**
 * @brief Test frame pointer chain validity
 */
void test_stack_frame_chain(void)
{
    printk("\n--- Stack Frame Chain Test ---\n");

    uint32_t ebp = get_ebp();
    uint32_t *frame_ptr = (uint32_t *)ebp;
    uint32_t depth = 0;
    const uint32_t max_depth = 10;

    printk("Walking frame pointer chain:\n");

    while (frame_ptr != NULL && depth < max_depth)
    {
        uint32_t return_address = *(frame_ptr + 1);
        uint32_t next_frame = *frame_ptr;

        printk("  [%d] Frame: 0x%08x, Return: 0x%08x\n", depth, (uint32_t)frame_ptr, return_address);

        if (next_frame == 0)
        {
            printk("       Reached end of frame chain\n");
            break;
        }

        if (next_frame <= (uint32_t)frame_ptr)
        {
            printk("       [WARN] Frame pointer not increasing (possible corruption)\n");
            break;
        }

        if ((next_frame % 4) != 0)
        {
            printk("       [WARN] Misaligned frame pointer\n");
            break;
        }

        frame_ptr = (uint32_t *)next_frame;
        depth++;
    }

    if (depth > 0)
    {
        printk("[PASS] Frame chain walked successfully (%d frames)\n", depth);
    }
    else
    {
        printk("[WARN] Could not walk frame chain\n");
    }
}

/**
 * @brief Test stack bounds
 */
void test_stack_bounds(void)
{
    printk("\n--- Stack Bounds Test ---\n");

    uint32_t esp = get_esp();
    uint32_t ebp = get_ebp();

    uint32_t local_on_stack = 0xDEADBEEF;
    uint32_t stack_usage = ebp - esp;

    printk("ESP (Stack Pointer): 0x%08x\n", esp);
    printk("EBP (Frame Pointer): 0x%08x\n", ebp);
    printk("Local variable addr: 0x%08x\n", (uint32_t)&local_on_stack);
    printk("Current stack usage: %d bytes\n", stack_usage);

    bool stack_valid = true;

    if (esp > ebp)
    {
        printk("[WARN] ESP > EBP (unusual stack state)\n");
        stack_valid = false;
    }

    if (stack_usage > 0x10000)
    {
        printk("[WARN] Stack usage exceeds 64KB (potential issue)\n");
        stack_valid = false;
    }

    if ((uint32_t)&local_on_stack < esp || (uint32_t)&local_on_stack > ebp)
    {
        printk("[INFO] Local variable outside ESP-EBP range (may be optimized)\n");
    }

    if (stack_valid)
    {
        printk("[PASS] Stack bounds appear valid\n");
    }
    else
    {
        printk("[FAIL] Stack bounds check failed\n");
    }
}

/**
 * @brief Dump current stack content
 */
void test_stack_dump(void)
{
    printk("\n--- Stack Memory Dump ---\n");

    uint32_t esp = get_esp();
    uint8_t *ptr = (uint8_t *)esp;
    const int32_t lines = 8;
    const int32_t bytes_per_line = 16;

    printk("Dumping %d bytes from ESP (0x%08x):\n\n", lines * bytes_per_line, esp);

    for (int32_t line = 0; line < lines; line++)
    {
        printk("0x%08x: ", (uint32_t)(ptr + line * bytes_per_line));

        for (int32_t byte = 0; byte < bytes_per_line; byte++)
        {
            printk("%02x ", ptr[line * bytes_per_line + byte]);
        }

        printk(" | ");

        for (int32_t byte = 0; byte < bytes_per_line; byte++)
        {
            uint8_t c = ptr[line * bytes_per_line + byte];
            if (c >= 32 && c <= 126)
            {
                printk("%c", c);
            }
            else
            {
                printk(".");
            }
        }

        printk("\n");
    }
}

/**
 * @brief Run comprehensive stack tests
 */
void test_stack(void)
{
    printk("\n");
    printk("========================================\n");
    printk("         Stack Tests                    \n");
    printk("========================================\n");

    test_stack_alignment();
    test_stack_growth();
    test_stack_frame_chain();
    test_stack_bounds();
    test_stack_dump();

    printk("\n========================================\n");
    printk("      Stack Tests Complete              \n");
    printk("========================================\n\n");
}
