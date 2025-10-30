# Process Management - Quick Start Guide

## Overview

Le système de gestion de processus du KFS kernel implémente les fonctionnalités suivantes :
- Création et gestion de processus
- Fork (duplication de processus)
- Exit et wait (terminaison et attente)
- Gestion des signaux
- Allocation mémoire par processus (mmap)
- Multitâche avec ordonnanceur round-robin

## Utilisation

### Compilation et exécution

```bash
make run
```

### Commandes disponibles dans le shell

Une fois le kernel démarré, tapez :

```
> test-processes
```

Cette commande lance la suite de tests complète qui démontre :
- Création de processus
- Fork et relations parent-enfant
- Exit et wait avec récupération du code de sortie
- Gestion des signaux
- Allocation mémoire (mmap/munmap)
- Multitâche

## Architecture

### Structure d'un processus

Chaque processus contient :
- **PID** : Identifiant unique
- **État** : UNUSED, READY, RUNNING, BLOCKED, ZOMBIE
- **UID** : Identifiant de l'utilisateur propriétaire
- **Mémoire** : Stack, heap, code, data/BSS
- **Signaux** : File d'attente de signaux et handlers
- **Relations** : Pointeurs parent/enfants
- **Contexte** : Registres CPU sauvegardés pour le context switch

### Organisation mémoire (par processus)

```
0x10000000 - Code segment (4 KB)
0x20000000 - Heap (expandable, initial 16 KB)
0x30000000 - Data/BSS (4 KB)
0x40000000 - Stack (4 KB)
```

### Ordonnanceur

- **Algorithme** : Round-robin simple
- **Quantum de temps** : 10 ticks (100ms à 100 Hz)
- **File d'attente** : FIFO pour les processus READY
- **Context switch** : Sauvegarde/restauration complète du contexte CPU

## API

### Gestion des processus

```c
// Créer un nouveau processus
Process *process_create(void (*entry_point)(void), const char *name, uint32_t uid);

// Forker le processus courant
Process *process_fork(Process *parent);

// Terminer un processus
void process_exit(Process *process, int32_t exit_code);

// Attendre un processus enfant
int32_t process_wait(Process *parent, int32_t pid, int32_t *exit_code);

// Obtenir le processus courant
Process *process_current(void);

// Obtenir un processus par PID
Process *process_get_by_pid(uint32_t pid);
```

### Gestion des signaux

```c
// Envoyer un signal à un processus
bool process_queue_signal(Process *process, uint32_t signal, interrupt_frame_t *frame);

// Définir un handler de signal
bool process_set_signal_handler(Process *process, uint32_t signal, signal_handler_t handler);

// Envoyer un signal (syscall helper)
int32_t process_kill(int32_t pid, uint32_t signal);
```

### Gestion mémoire

```c
// Allouer de la mémoire pour un processus
void *process_mmap(Process *process, uint32_t size);

// Libérer de la mémoire
int32_t process_munmap(Process *process, void *addr, uint32_t size);
```

### Ordonnanceur

```c
// Initialiser l'ordonnanceur
void scheduler_init(void);

// Activer l'ordonnanceur
void scheduler_enable(void);

// Désactiver l'ordonnanceur
void scheduler_disable(void);

// Céder le CPU (yield)
void scheduler_yield(void);
```

### Helpers syscall

```c
// Fork
int32_t sys_fork_helper(void);

// Exit
void sys_exit_helper(int32_t status);

// Wait
int32_t sys_wait_helper(int32_t pid, int32_t *status);

// Get UID
uint32_t sys_getuid_helper(void);

// Get PID
int32_t sys_getpid_helper(void);

// Get parent PID
int32_t sys_getppid_helper(void);

// Signal
int32_t sys_signal_helper(uint32_t signum, signal_handler_t handler);

// Kill
int32_t sys_kill_helper(int32_t pid, uint32_t sig);

// Memory management
void *sys_sbrk_helper(int32_t increment);
void *sys_mmap_helper(void *addr, uint32_t length, int32_t prot, int32_t flags);
int32_t sys_munmap_helper(void *addr, uint32_t length);
```

## Exemple : Créer et exécuter un processus

```c
// Fonction à exécuter dans le processus
void my_process_function(void)
{
    printk("Hello from process %d\n", sys_getpid_helper());
    
    for (int i = 0; i < 5; i++) {
        printk("Iteration %d\n", i);
    }
    
    sys_exit_helper(0);
}

// Créer le processus
Process *p = process_create(my_process_function, "my_process", 1000);
if (p != NULL) {
    printk("Created process with PID %u\n", p->pid);
}
```

## Exemple : Fork et wait

```c
// Dans le processus parent
Process *parent = process_current();
Process *child = process_fork(parent);

if (child == NULL) {
    // Nous sommes dans le processus enfant (fork retourne NULL)
    printk("Child process: PID %d\n", sys_getpid_helper());
    sys_exit_helper(42);
} else {
    // Nous sommes dans le processus parent
    printk("Parent: created child with PID %u\n", child->pid);
    
    int32_t status;
    int32_t pid = sys_wait_helper(child->pid, &status);
    printk("Child %d exited with status %d\n", pid, status);
}
```

## Exemple : Gestion des signaux

```c
// Handler de signal personnalisé
void my_signal_handler(uint32_t signal, interrupt_frame_t *frame)
{
    printk("Received signal %u\n", signal);
}

// Enregistrer le handler
Process *p = process_current();
process_set_signal_handler(p, SIGUSR1, my_signal_handler);

// Envoyer un signal
process_kill(p->pid, SIGUSR1);
```

## Tests

La suite de tests complète est disponible via :

```c
test_processes();
```

Ou dans le shell :

```
> test-processes
```

Les tests incluent :
1. **test_process_creation** : Création de processus
2. **test_process_fork** : Fork avec relations parent-enfant
3. **test_process_wait** : Exit et wait avec code de sortie
4. **test_process_signals** : File d'attente et délivrance de signaux
5. **test_process_memory** : Allocation mémoire (mmap)
6. **test_exec_fn** : Exécution de fonction comme processus
7. **test_multitasking** : Configuration du multitâche

## Limitations actuelles

1. **Pas de Copy-On-Write** : Le fork fait une copie superficielle (mémoire partagée)
2. **Pas de mode utilisateur** : Tous les processus s'exécutent en mode noyau
3. **Pas de chargement ELF** : Impossible d'exécuter des binaires externes
4. **Ordonnanceur simple** : Round-robin basique, pas de priorités
5. **Pas d'IPC** : Communication inter-processus non implémentée

## Évolutions futures

1. Implémentation Copy-On-Write pour fork
2. Séparation mode utilisateur/noyau
3. Vérification des privilèges (basée sur UID)
4. Chargement de binaires ELF
5. Communication inter-processus (pipes, sockets)
6. Ordonnancement avec priorités
7. Interface syscall complète (int 0x80)

## Références

- `src/process/process.h` - Structures et API principales
- `src/process/process.c` - Implémentation des processus
- `src/process/scheduler.h` - API de l'ordonnanceur
- `src/process/scheduler.c` - Implémentation de l'ordonnanceur
- `src/process/syscall_helpers.h` - Helpers syscall
- `src/test_tools/process/process_test.c` - Suite de tests
- `docs/process_implementation.md` - Documentation détaillée

## Conformité KFS-5

✅ **V.1 Data** : Structure complète, relations, signaux  
✅ **V.2 Memory** : Allocation par pages, mémoire virtuelle, mmap  
✅ **V.3 Execution** : Multitâche round-robin  
✅ **V.4 Testing** : exec_fn et suite de tests complète  
✅ **V.5 Other** : mmap, intégration IDT, secteurs BSS/data  

Toutes les exigences obligatoires de KFS-5 sont implémentées et testées.
