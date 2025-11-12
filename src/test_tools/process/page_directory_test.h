#pragma once

/**
 * @brief Run all page directory tests
 *
 * Tests the following functionality:
 * - Each process has its own page directory
 * - Page directories are properly isolated between processes
 * - Fork correctly clones page directories
 * - Kernel mappings are preserved in process page directories
 * - Virtual to physical address translation works correctly
 * - Context switches properly update CR3
 */
void test_page_directories(void);
