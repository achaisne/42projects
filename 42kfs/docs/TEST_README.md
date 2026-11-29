# Test Tools Directory

This directory contains comprehensive test suites for the ft_kfs kernel.

## Directory Structure

```
test_tools/
├── 42sh/                   # Interactive test shell
│   ├── shell.c            # Shell implementation with test commands
│   └── shell.h            # Shell header
│
├── gdt/                    # Global Descriptor Table tests
│   ├── gdt_test.c         # GDT structure, selectors, privilege levels
│   └── gdt_test.h
│
├── stack/                  # Stack tests
│   ├── stack_test.c       # Stack alignment, growth, frame chain
│   └── stack_test.h
│
├── memory/                 # Memory management tests
│   ├── memory_test.c      # Physical/virtual memory, paging
│   ├── memory_test.h
│   ├── memory_allocator_test.c  # kmalloc/vmalloc tests
│   └── memory_allocator_test.h
│
├── interrupts/            # Interrupt and exception tests
│   ├── interrupt_test.c   # IRQ handling, signals
│   ├── interrupt_test.h
│   ├── exception_test.c   # CPU exception handling
│   └── exception_test.h
│
├── syscalls/              # System call tests
│   ├── syscall_test.c     # INT 0x80, sys_write, sys_read
│   ├── syscall_test.h
│   └── syscall_test_example.c
│
├── test_suite.c           # Central test suite coordinator
├── test_suite.h
├── TEST_DOCUMENTATION.md  # Comprehensive test documentation
└── README.md             # This file
```

## Quick Start

### Build and Run

```bash
# Build the kernel with tests
make

# Run in QEMU
make run

# Or debug with GDB
make debug
```

### Using the Test Shell

Once the kernel boots, you'll see the `42sh` prompt:

```
42>
```

Type `help` to see all available commands, or `test-list` to see all test suites.

## Available Test Suites

### Architecture Tests
- **test-gdt**: Tests GDT structure, segment selectors, and privilege levels
- **test-stack**: Tests stack alignment, growth direction, and frame pointer chain

### Memory Tests
- **test-memory**: Tests physical/virtual memory allocation and paging
- **test-alloc**: Tests kernel memory allocators (kmalloc/vmalloc)

### Interrupt Tests
- **test-interrupts**: Tests IRQ handling and signal system
- **test-exceptions**: Tests CPU exception handling (breakpoint, overflow, etc.)

### System Call Tests
- **test-syscalls**: Tests system call infrastructure (INT 0x80)

### Comprehensive Testing
- **test-all**: Runs ALL test suites in sequence

## Test Output Format

Tests use a consistent output format:

- `[PASS]` - Test passed successfully
- `[FAIL]` - Test failed
- `[WARN]` - Warning, test passed but with caveats
- `[INFO]` - Informational message
- `[SKIP]` - Test skipped (usually for safety reasons)

## Adding New Tests

See [TEST_DOCUMENTATION.md](TEST_DOCUMENTATION.md) for detailed instructions on:
- How to create new test files
- How to integrate tests into the shell
- Best practices for test development
- Test output formatting guidelines

## Test Categories

### 1. Core Architecture (`gdt/`, `stack/`)
Tests that verify the fundamental CPU architecture setup:
- Segment descriptors and selectors
- Stack structure and integrity
- Privilege levels

### 2. Memory Management (`memory/`)
Tests for the memory subsystem:
- Physical page allocation
- Virtual memory mapping
- Kernel/user space allocators
- Memory leak detection

### 3. Interrupts & Exceptions (`interrupts/`)
Tests for interrupt handling:
- IRQ setup and dispatching
- Signal system
- CPU exception handlers
- Timer interrupts

### 4. System Calls (`syscalls/`)
Tests for system call interface:
- INT 0x80 mechanism
- Syscall parameter passing
- Error handling
- Individual syscall implementations

## Safety Notes

⚠️ Some tests can crash the system if exception handlers aren't properly set up:
- Invalid opcode tests
- Page fault tests
- General protection fault tests

These dangerous tests are disabled by default and must be explicitly enabled in the source code.

## Debugging Tests

### View Kernel Stack
```
print-kernel-stack
```

### View CPU Registers
```
print-registers
```

### View CPU Information
```
cpuid
```

## Integration with Kernel

All tests are compiled into the kernel binary. The shell (`42sh`) provides an interactive interface to run tests without rebuilding.

Tests can be invoked programmatically from kernel code:

```c
#include "test_tools/test_suite.h"

void some_kernel_function(void)
{
    // Run specific test
    test_gdt();
    
    // Or run all tests
    test_all();
}
```

## Test Development Guidelines

1. **Non-destructive**: Tests should not crash the system
2. **Informative**: Provide clear output explaining what's being tested
3. **Self-contained**: Tests should clean up after themselves
4. **Documented**: Use Doxygen comments
5. **Consistent**: Follow the project's C coding standards

## Continuous Integration

Tests are designed to be run:
- During development (via shell)
- On every kernel boot (optional)
- In automated CI/CD pipelines (future)

## See Also

- [TEST_DOCUMENTATION.md](TEST_DOCUMENTATION.md) - Detailed test documentation
- [INTERRUPT_TESTS.md](interrupts/INTERRUPT_TESTS.md) - Interrupt test specifics
- [../../docs/](../../docs/) - General kernel documentation
