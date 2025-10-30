#pragma once

#include <stdint.h>

/**
 * @brief Run comprehensive GDT (Global Descriptor Table) tests
 *
 * Tests include:
 * - GDT structure verification
 * - Segment selectors validation
 * - Privilege level checks
 * - Code/Data segment access
 * - TSS validation
 */
void test_gdt(void);

/**
 * @brief Test GDT structure and entries
 */
void test_gdt_structure(void);

/**
 * @brief Test segment selectors and segment loading
 */
void test_gdt_selectors(void);

/**
 * @brief Test privilege levels and protection rings
 */
void test_gdt_privilege_levels(void);
