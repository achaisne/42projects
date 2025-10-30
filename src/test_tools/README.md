# Test Tools

This directory contains libs and programs to test the kernel and emulate userspace programs.

## Available Test Suites

### Memory Tests

- `memory_test.c/h` : Tests de base pour la gestion de la mémoire
- `memory_allocator_test.c/h` : Tests de l'allocateur mémoire (kmalloc/kfree)

### System Call Tests

- `syscall_test.c/h` : Tests de l'infrastructure des appels système (INT 0x80)
  - Tests de `sys_write` (stdout/stderr)
  - Tests de `sys_read` (stub)
  - Tests de syscalls invalides
  - Wrappers pour appeler les syscalls depuis le kernel

### Shell

- `42sh/` : Implémentation d'un mini-shell pour tester les interactions utilisateur

## Usage

Pour utiliser les tests dans votre kernel, incluez les headers appropriés et appelez les fonctions de test :

```c
#include "syscall_test.h"

// Dans votre fonction kernel principale
test_syscalls();
```
