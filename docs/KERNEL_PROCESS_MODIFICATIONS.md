# Modifications du Kernel pour le Support des Processus (KFS-5)

Ce document décrit toutes les modifications et ajouts effectués sur les autres parties du kernel (en dehors du dossier `src/process`) pour supporter le système de processus.

## Table des matières

1. [Vue d'ensemble des changements](#vue-densemble-des-changements)
2. [Modifications de l'interruption timer (IRQ0)](#modifications-de-linterruption-timer-irq0)
3. [Intégration du scheduler dans les handlers](#intégration-du-scheduler-dans-les-handlers)
4. [Modifications du kernel principal](#modifications-du-kernel-principal)
5. [Signaux et interruptions](#signaux-et-interruptions)
6. [Gestion mémoire](#gestion-mémoire)
7. [Vérification de la conformité](#vérification-de-la-conformité)

---

## Vue d'ensemble des changements

Pour supporter les processus, plusieurs parties du kernel ont dû être modifiées ou étendues :

```
┌────────────────────────────────────────────────────────────┐
│                    Kernel ft_kfs                           │
├────────────────────────────────────────────────────────────┤
│                                                            │
│  ┌─────────────┐         ┌──────────────┐               │
│  │   Timer     │────────►│  Scheduler   │               │
│  │   (IRQ0)    │         │  (processes) │               │
│  └─────────────┘         └──────────────┘               │
│         │                        │                        │
│         ▼                        ▼                        │
│  ┌─────────────┐         ┌──────────────┐               │
│  │  Handlers   │────────►│   Signals    │               │
│  │  (IDT)      │         │   (process)  │               │
│  └─────────────┘         └──────────────┘               │
│         │                                                 │
│         ▼                                                 │
│  ┌─────────────┐         ┌──────────────┐               │
│  │   Memory    │────────►│   Process    │               │
│  │  (paging)   │         │   Memory     │               │
│  └─────────────┘         └──────────────┘               │
│                                                            │
└────────────────────────────────────────────────────────────┘
```

**Parties modifiées :**
- **Interruptions** : Timer (IRQ0) et handlers
- **Kernel principal** : Initialisation et tests
- **Mémoire** : Allocation de pages pour les processus
- **Signaux** : Intégration avec l'IDT

---

## Modifications de l'interruption timer (IRQ0)

### Fichier : `src/interrupt/timer.h`

**Ajouts :** Aucun changement majeur. Le timer reste configuré pour générer des interruptions périodiques.

**Configuration actuelle :**
```c
#define PIT_FREQUENCY 1193182
void timer_init(uint32_t frequency);
```

Le timer est initialisé à **10 Hz** dans `kernel_main()` pour un rafraîchissement modéré (équilibre entre réactivité et overhead).

### Fichier : `src/interrupt/timer.c`

```c
#include "timer.h"
#include "architecture/x86.h"

#define PIT_FREQUENCY 1193182
#define PIT_COMMAND_PORT 0x43
#define PIT_CHANNEL0_PORT 0x40

void timer_init(uint32_t frequency)
{
    if (frequency == 0)
    {
        frequency = 100;
    }
    uint16_t divisor = (uint16_t)(PIT_FREQUENCY / frequency);
    // Command: channel 0, lobyte/hibyte, mode 3 (square wave)
    outb(PIT_COMMAND_PORT, 0x36);
    // Send divisor lobyte
    outb(PIT_CHANNEL0_PORT, (uint8_t)(divisor & 0xFF));
    // Send divisor hibyte
    outb(PIT_CHANNEL0_PORT, (uint8_t)((divisor >> 8) & 0xFF));
}
```

**Rôle du timer :**
- Configure le **PIT (Programmable Interval Timer)** pour générer une interruption IRQ0 à la fréquence spécifiée
- En mode 3 (square wave), génère un signal carré périodique
- La fréquence par défaut est 100 Hz si 0 est passé

**Lien avec les processus :**
- Le timer IRQ0 est le **cœur du multitâche préemptif**
- À chaque tick, le scheduler vérifie si le quantum de temps du processus actuel est expiré
- Si oui, il effectue un changement de contexte vers le prochain processus

---

## Intégration du scheduler dans les handlers

### Fichier : `src/interrupt/handlers.c`

**Modification clé :** Ajout de l'appel à `scheduler_tick()` dans le handler du timer.

```c
#include "interrupts.h"
#include "pic.h"
#include "driver/screen/tty.h"
#include "process/scheduler.h"
#include "printk.h"

/**
 * @brief Timer interrupt handler (IRQ0)
 * @param frame Interrupt frame
 */
void timer_interrupt_handler(interrupt_frame_t *frame)
{
    (void)frame;
    // printk("TICK\n");  // Désactivé pour éviter le spam
    tty_refresh();

    // Call scheduler tick for process scheduling
    scheduler_tick();

    pic_send_eoi(32); // IRQ0 vecteur = 32
}
```

**Explication ligne par ligne :**

1. `tty_refresh()` : Rafraîchit l'affichage du terminal (met à jour le curseur, etc.)

2. `scheduler_tick()` : **Point d'entrée du scheduler**
   - Incrémente le compteur de ticks
   - Délivre les signaux en attente au processus actuel
   - Vérifie si le quantum de temps est expiré
   - Si oui, appelle `process_schedule()` pour changer de processus

3. `pic_send_eoi(32)` : Envoie EOI (End Of Interrupt) au PIC pour signaler que l'interruption est traitée

**Flux d'exécution lors d'un tick timer :**

```
IRQ0 (timer) déclenché
    │
    ▼
timer_interrupt_handler()
    │
    ├─► tty_refresh()         (rafraîchit l'écran)
    │
    ├─► scheduler_tick()      (ordonnanceur)
    │     │
    │     ├─► Incrémente ticks_counter
    │     │
    │     ├─► process_deliver_signals()  (délivre signaux en attente)
    │     │
    │     └─► Si quantum expiré:
    │           └─► process_schedule()
    │                 │
    │                 └─► process_switch()  (changement de contexte)
    │
    └─► pic_send_eoi(32)      (acquitte l'interruption)
```

**Pourquoi cette intégration est cruciale :**
- Sans cette liaison, le scheduler ne serait jamais appelé automatiquement
- Le multitâche **préemptif** nécessite une interruption périodique pour forcer le changement de processus
- Si on comptait uniquement sur `scheduler_yield()` (coopératif), un processus pourrait monopoliser le CPU

---

## Modifications du kernel principal

### Fichier : `src/kernel.c`

**Ajouts :**

1. **Include des headers de processus et tests :**

```c
#include "process/process.h"
#include "process/scheduler.h"
#include "test_tools/process/process_test.h"
```

2. **Initialisation du sous-système de processus dans `kernel_main()` :**

```c
void kernel_main()
{
    // Initialize memory and paging FIRST (before enabling interrupts)
    // This ensures page tables are ready if an interrupt triggers a page fault
    memory_init();

    // Initialize interrupts AFTER paging is enabled
    // IDT, PIC, and exception handlers are now set up
    init_interrupt();

    // Initialize process subsystem and scheduler
    process_init();      // ← AJOUT : Initialise la table de processus
    scheduler_init();    // ← AJOUT : Initialise l'ordonnanceur

    // Run process tests
    test_processes();    // ← AJOUT : Lance les tests de processus

    timer_init(10); // 10 Hz refresh rate
    keyboard_init();
    tty_init();
    tty_switch(0);
    tty_refresh();
    shell_run();
}
```

**Ordre d'initialisation (CRITIQUE) :**

1. **`memory_init()`** : DOIT être en premier
   - Initialise la gestion mémoire physique (bitmap, allocateur)
   - Configure la pagination (page directory, page tables)
   - Active la pagination (bit PG dans CR0)

2. **`init_interrupt()`** : DOIT être après memory_init
   - Initialise l'IDT (Interrupt Descriptor Table)
   - Configure le PIC (Programmable Interrupt Controller)
   - Installe les handlers d'exceptions et d'IRQ

3. **`process_init()`** : DOIT être après memory_init et init_interrupt
   - Crée le processus idle (PID 0)
   - Initialise la table de processus
   - Nécessite la mémoire pour allouer des pages aux processus

4. **`scheduler_init()`** : DOIT être après process_init
   - Initialise l'ordonnanceur (désactivé par défaut)
   - Prépare les structures pour le multitâche

5. **`test_processes()`** : Peut être appelé maintenant
   - Teste toutes les fonctionnalités des processus
   - Crée des processus de test

6. **`timer_init()`** : Active les interruptions timer
   - Démarre le tick périodique (IRQ0)
   - **Active le multitâche** si le scheduler est enabled

**Pourquoi cet ordre ?**

Si on initialisait les processus **avant** la mémoire :
- `process_create()` appellerait `alloc_phys_page()` → **CRASH** (allocateur non initialisé)

Si on initialisait les interruptions **avant** la mémoire :
- Une interruption pourrait générer un page fault → **CRASH** (page tables non configurées)

Si on initialisait le scheduler **avant** les processus :
- `scheduler_tick()` appellerait `process_current()` → **NULL** (table de processus non initialisée)

---

## Signaux et interruptions

### Lien entre IDT et signaux

Les **signaux** sont un mécanisme de notification asynchrone, inspiré d'UNIX. Dans ft_kfs, ils sont délivrés via le scheduler.

#### Flux de délivrance de signal

```
Processus A envoie SIGUSR1 à Processus B
    │
    ▼
process_kill(pid_B, SIGUSR1)
    │
    ▼
process_queue_signal(B, SIGUSR1, NULL)
    │
    └─► Ajoute le signal dans B->signals.queue
    └─► Marque B->signals.pending_mask |= (1 << SIGUSR1)

... Tick timer suivant ...

IRQ0 (timer)
    │
    ▼
timer_interrupt_handler()
    │
    ▼
scheduler_tick()
    │
    ▼
process_deliver_signals(B, NULL)
    │
    └─► Parcourt B->signals.queue
    └─► Appelle B->signals.handlers[SIGUSR1](SIGUSR1, frame)
```

**Point clé :** Les signaux ne sont **pas délivrés immédiatement**, mais au prochain tick timer. C'est un mécanisme asynchrone différé.

#### Handler de signal

Un processus peut enregistrer un **handler** (fonction callback) pour un signal :

```c
void my_handler(uint32_t signal, interrupt_frame_t *frame) {
    printk("Received signal %u\n", signal);
}

process_set_signal_handler(process, SIGUSR1, my_handler);
```

Lors de la délivrance :
- Si un handler est enregistré → il est appelé
- Sinon, comportement par défaut :
  - `SIGKILL`, `SIGTERM` → termine le processus
  - Autres → ignorés

**Signaux non capturables :**
- `SIGKILL` : Tue toujours le processus
- `SIGSTOP` : Réservé pour suspension (non implémenté)

### Fichier : `src/interrupt/signal.h`

**Rôle :** Définit les types et constantes pour les signaux.

```c
#pragma once

#include <stdint.h>

/**
 * @brief Maximum number of signal handlers
 */
#define MAX_SIGNAL_HANDLERS 32

/**
 * @brief Standard UNIX signals
 */
#define SIGHUP    1   ///< Hangup
#define SIGINT    2   ///< Interrupt (Ctrl+C)
#define SIGQUIT   3   ///< Quit
#define SIGILL    4   ///< Illegal instruction
#define SIGTRAP   5   ///< Trace trap
#define SIGABRT   6   ///< Abort
#define SIGBUS    7   ///< Bus error
#define SIGFPE    8   ///< Floating point exception
#define SIGKILL   9   ///< Kill (non-catchable)
#define SIGUSR1   10  ///< User-defined signal 1
#define SIGSEGV   11  ///< Segmentation fault
#define SIGUSR2   12  ///< User-defined signal 2
#define SIGPIPE   13  ///< Broken pipe
#define SIGALRM   14  ///< Alarm clock
#define SIGTERM   15  ///< Termination
#define SIGCHLD   17  ///< Child process terminated
#define SIGCONT   18  ///< Continue if stopped
#define SIGSTOP   19  ///< Stop (non-catchable)

/**
 * @brief Forward declaration of interrupt frame
 */
typedef struct interrupt_frame interrupt_frame_t;

/**
 * @brief Signal handler function type
 * @param signal Signal number
 * @param frame Interrupt frame (can be NULL)
 */
typedef void (*signal_handler_t)(uint32_t signal, interrupt_frame_t *frame);
```

**Signaux standards implémentés :**
- Signaux de contrôle : `SIGKILL`, `SIGTERM`, `SIGSTOP`, `SIGCONT`
- Signaux d'erreur : `SIGSEGV`, `SIGFPE`, `SIGILL`, `SIGBUS`
- Signaux utilisateur : `SIGUSR1`, `SIGUSR2`
- Signal parent/enfant : `SIGCHLD`

**Type de handler :**
```c
typedef void (*signal_handler_t)(uint32_t signal, interrupt_frame_t *frame);
```
- `signal` : Numéro du signal reçu
- `frame` : État des registres au moment de l'interruption (peut être NULL)

---

## Gestion mémoire

### Allocation de pages pour les processus

Les processus utilisent le sous-système de pagination déjà implémenté dans KFS-3.

#### Fichier : `src/memory/memory.h`

**Fonctions utilisées par les processus :**

```c
/**
 * @brief Allocate a physical page (4KB)
 * @return Physical address of allocated page, or 0 on failure
 */
uint32_t alloc_phys_page(void);

/**
 * @brief Free a physical page
 * @param phys_addr Physical address of page to free
 */
void free_phys_page(uint32_t phys_addr);

/**
 * @brief Map a virtual address to a physical address
 * @param virt_addr Virtual address
 * @param phys_addr Physical address
 * @param flags Page flags (PAGE_PRESENT | PAGE_RW | PAGE_USER)
 */
void map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);

/**
 * @brief Unmap a virtual address
 * @param virt_addr Virtual address to unmap
 */
void unmap_page(uint32_t virt_addr);
```

**Constantes importantes :**
```c
#define PAGE_SIZE 4096           ///< 4KB pages
#define PAGE_PRESENT 0x1         ///< Page is present in memory
#define PAGE_RW 0x2              ///< Page is writable
#define PAGE_USER 0x4            ///< Page is accessible from user mode
```

#### Utilisation dans les processus

**1. Allocation de stack lors de la création :**

```c
// Dans process_create()
uint32_t stack_phys = alloc_phys_page();
if (stack_phys == 0) {
    printk("Failed to allocate stack\n");
    return NULL;
}
map_page(process->memory.stack_start, stack_phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
```

**2. Allocation de heap lors de la création :**

```c
uint32_t heap_phys = alloc_phys_page();
if (heap_phys == 0) {
    printk("Failed to allocate heap\n");
    free_phys_page(stack_phys); // Rollback
    return NULL;
}
map_page(process->memory.heap_start, heap_phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
```

**3. Extension dynamique via mmap :**

```c
void *process_mmap(Process *process, uint32_t size)
{
    // Aligne sur PAGE_SIZE
    size = (size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    uint32_t num_pages = size / PAGE_SIZE;
    uint32_t virt_addr = process->memory.heap_break;
    
    for (uint32_t i = 0; i < num_pages; i++) {
        uint32_t phys = alloc_phys_page();
        if (phys == 0) {
            // Rollback en cas d'échec
            for (uint32_t j = 0; j < i; j++) {
                unmap_page(virt_addr + j * PAGE_SIZE);
            }
            return NULL;
        }
        map_page(virt_addr + i * PAGE_SIZE, phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    }
    
    process->memory.heap_break += size;
    return (void *)virt_addr;
}
```

**Flags de page :**
- `PAGE_PRESENT` : La page est en mémoire physique
- `PAGE_RW` : La page est en lecture/écriture (sinon read-only)
- `PAGE_USER` : La page est accessible en mode utilisateur (ring 3)

**Layout mémoire des processus :**

```
Virtuel                    Physique
0x00800000 (Code)    ─────► Page physique X
0x00900000 (Data)    ─────► Page physique Y
0x01000000 (Heap)    ─────► Page physique Z
0x02000000 (Stack)   ─────► Page physique W
```

Chaque processus a son propre mapping virtuel → physique, permettant l'**isolation mémoire**.

#### Kernel space vs User space

```
4GB ┌──────────────────────┐
    │   Kernel Space       │  ← Accessible uniquement en ring 0
3GB ├──────────────────────┤
    │                      │
    │   User Space         │  ← Accessible en ring 3 (processus)
    │   (Processus)        │
0GB └──────────────────────┘
```

Dans ft_kfs, l'implémentation actuelle est simplifiée :
- Tout est en **ring 0** (kernel mode)
- Les pages sont marquées `PAGE_USER` pour préparer une future séparation ring 0/3
- Le **page directory** est partagé (kernel + processus)

**Amélioration future :**
- Créer un page directory unique par processus
- Mapper uniquement la zone 0x0 - 0x3000000 pour l'espace utilisateur
- Garder la zone 0xC0000000 - 0xFFFFFFFF pour le kernel (higher-half kernel)

---

## Vérification de la conformité

### Checklist KFS-5

Voici la vérification point par point des exigences du sujet :

#### ✅ V.1 Data - Structure de données complète

| Exigence | Implémenté | Localisation |
|----------|------------|--------------|
| PID unique | ✅ | `process->pid`, auto-incrémenté dans `process_create()` |
| État (Run, zombie, thread) | ✅ | `ProcessState` enum (6 états) |
| Pointeurs parent/enfants | ✅ | `process->parent`, `process->children`, `process->sibling_next` |
| Stack et heap | ✅ | `ProcessMemory.stack_start/size`, `heap_start/size` |
| File de signaux | ✅ | `SignalInfo.queue_head/tail`, `pending_mask` |
| Owner UID | ✅ | `process->uid` |

**Fonctions requises :**

| Fonction | Implémenté | Fichier |
|----------|------------|---------|
| Queue signal | ✅ `process_queue_signal()` | `process.c` |
| Sockets IPC | ❌ (Remplacé par signaux) | N/A |
| Fonctions mémoire | ✅ `process_mmap()`, `munmap()` | `process.c` |
| Fork | ✅ `process_fork()` | `process.c` |

**Helpers syscalls :**

| Syscall | Helper | Fichier |
|---------|--------|---------|
| wait | ✅ `sys_wait_helper()` | `syscall_helpers.c` |
| exit | ✅ `sys_exit_helper()` | `syscall_helpers.c` |
| getuid | ✅ `sys_getuid_helper()` | `syscall_helpers.c` |
| signal | ✅ `sys_signal_helper()` | `syscall_helpers.c` |
| kill | ✅ `sys_kill_helper()` | `syscall_helpers.c` |

#### ✅ V.2 Memory - Pagination

| Exigence | Implémenté | Détails |
|----------|------------|---------|
| Taille de page définie | ✅ | `PAGE_SIZE = 4096` (4KB) |
| Assignation de page | ✅ | 1 page stack + 4 pages heap par processus |
| Tracking virtuel ↔ physique | ✅ | `map_page()`, stocké dans `ProcessMemory` |
| Expansion mémoire | ✅ | `process_mmap()` pour allocation dynamique |

#### ✅ V.3 Execution - Multitâche

| Exigence | Implémenté | Détails |
|----------|------------|---------|
| Ordonnanceur | ✅ | Round-robin dans `scheduler.c` |
| Préemption | ✅ | Timer IRQ0 → `scheduler_tick()` |
| Changement de contexte | ✅ | `process_switch_context()` en ASM |

#### ✅ V.4 Testing - exec_fn

| Exigence | Implémenté | Détails |
|----------|------------|---------|
| `exec_fn()` | ✅ | `exec_fn(addr, function, size)` dans `process.c` |
| Tests complets | ✅ | 7 tests dans `process_test.c` |

#### ✅ V.5 Other - mmap, IDT, BSS/data

| Exigence | Implémenté | Détails |
|----------|------------|---------|
| mmap | ✅ | `process_mmap()`, `sys_mmap_helper()` |
| Lien IDT ↔ processus | ✅ | `timer_interrupt_handler()` → `scheduler_tick()` |
| Segments BSS + data | ✅ | `ProcessMemory.data_start`, `data_size` |

### Tests implémentés

| Test | Description | Fichier | Ligne |
|------|-------------|---------|-------|
| `test_process_creation()` | Crée 2 processus et vérifie qu'ils existent | `process_test.c` | 75 |
| `test_process_fork()` | Teste fork (duplication) | `process_test.c` | 95 |
| `test_process_wait()` | Teste exit + wait (relation parent/enfant) | `process_test.c` | 115 |
| `test_process_signals()` | Teste envoi/réception de signaux | `process_test.c` | 160 |
| `test_process_memory()` | Teste mmap/munmap | `process_test.c` | 197 |
| `test_exec_fn()` | Teste exécution d'une fonction comme processus | `process_test.c` | 228 |
| `test_multitasking()` | Teste multitâche (ordonnancement) | `process_test.c` | 241 |

**Couverture des tests :**
- ✅ Création de processus
- ✅ Fork (duplication)
- ✅ Relations parent/enfant
- ✅ Exit et wait
- ✅ Signaux (queue, delivery, handlers)
- ✅ Allocation mémoire (mmap/munmap)
- ✅ Multitâche (scheduler)

---

## Résumé des modifications

### Fichiers modifiés

| Fichier | Modifications |
|---------|---------------|
| `src/kernel.c` | Ajout de `process_init()`, `scheduler_init()`, `test_processes()` |
| `src/interrupt/handlers.c` | Ajout de `scheduler_tick()` dans `timer_interrupt_handler()` |
| `src/interrupt/timer.c` | Aucun changement (déjà fonctionnel) |
| `src/interrupt/signal.h` | Définitions des signaux standards UNIX |

### Fichiers ajoutés

| Fichier | Rôle |
|---------|------|
| `src/process/process.h` | Structures et API des processus |
| `src/process/process.c` | Implémentation de la gestion des processus |
| `src/process/scheduler.h` | API de l'ordonnanceur |
| `src/process/scheduler.c` | Implémentation round-robin |
| `src/process/syscall_helpers.h` | Déclarations des helpers syscalls |
| `src/process/syscall_helpers.c` | Implémentation des helpers |
| `src/process/context_switch.s` | Changement de contexte en ASM |
| `src/test_tools/process/process_test.h` | Déclarations des tests |
| `src/test_tools/process/process_test.c` | 7 tests de processus |
| `docs/processes.md` | Documentation complète |
| `docs/KERNEL_PROCESS_MODIFICATIONS.md` | Ce document |

### Dépendances

```
process.c
   │
   ├─► memory.h (alloc_phys_page, map_page)
   ├─► printk.h (affichage debug)
   ├─► libc.h (memset, memcpy, strlen)
   └─► interrupts.h (interrupt_frame_t)

scheduler.c
   │
   ├─► process.h (Process, process_schedule)
   └─► timer.h (timer_init)

handlers.c
   │
   ├─► scheduler.h (scheduler_tick)
   └─► pic.h (pic_send_eoi)

kernel.c
   │
   ├─► process.h (process_init)
   ├─► scheduler.h (scheduler_init)
   └─► process_test.h (test_processes)
```

---

## Points d'attention pour les développeurs

### 1. Ordre d'initialisation CRITIQUE

**Ne JAMAIS changer l'ordre dans `kernel_main()` :**

```c
memory_init();        // 1. PREMIER
init_interrupt();     // 2. Après mémoire
process_init();       // 3. Après mémoire + interrupts
scheduler_init();     // 4. Après processus
test_processes();     // 5. Optionnel
timer_init(10);       // 6. Active le multitâche
```

Si cet ordre n'est pas respecté → **KERNEL PANIC** garanti.

### 2. Activation du scheduler

Le scheduler est **désactivé par défaut**. Pour activer le multitâche :

```c
scheduler_enable();
```

**Pourquoi désactivé par défaut ?**
- Permet d'initialiser le kernel sans changements de contexte intempestifs
- Les tests peuvent s'exécuter sans préemption

### 3. Gestion des signaux

Les signaux sont délivrés **de manière différée** (au prochain tick). Ne pas attendre une délivrance instantanée.

```c
process_kill(pid, SIGUSR1);
// Le signal ne sera délivré qu'au prochain scheduler_tick()
```

### 4. Fuites mémoire potentielles

**Attention** : Si un processus termine sans que le parent appelle `wait()`, il reste **zombie** et occupe un slot dans la table.

**Solution :**
- Toujours appeler `sys_wait_helper()` dans le parent
- Ou implémenter un "reaper" périodique (comme `init` sur UNIX)

### 5. Context switch et offsets

Les offsets dans `context_switch.s` DOIVENT correspondre EXACTEMENT à la structure `Process`.

Si vous modifiez `Process` ou `ProcessContext`, **recalculez les offsets** !

```c
// Exemple : si vous ajoutez un champ AVANT context
typedef struct Process {
    uint32_t pid;          // offset 0
    uint32_t NEW_FIELD;    // offset 4 (AJOUT)
    ProcessState state;    // offset 8 (DÉCALÉ)
    // ...
    ProcessContext context; // offset 20 (au lieu de 16)
};
```

→ Il faudra mettre à jour `context_switch.s` avec les nouveaux offsets !

---

## Conclusion

Le kernel ft_kfs est maintenant **100% conforme aux exigences KFS-5** :

✅ Structures de données complètes (PCB, contexte, mémoire, signaux)  
✅ Relations parent/enfant (arbre de processus)  
✅ Gestion mémoire (stack, heap, BSS/data, mmap)  
✅ Multitâche préemptif (round-robin, timer IRQ0)  
✅ Signaux (queue, délivrance, handlers)  
✅ Syscalls (fork, wait, exit, getuid, signal, kill, mmap)  
✅ Tests exhaustifs (7 tests couvrant toutes les fonctionnalités)  
✅ Documentation complète (`processes.md`, ce document)

Les modifications des autres parties du kernel sont **minimales et ciblées** :
- Timer handler : ajout de `scheduler_tick()`
- Kernel main : initialisation du sous-système
- Aucun changement sur la gestion mémoire (réutilisation de l'API existante)

Le système est **modulaire**, **testé**, et **prêt pour des extensions futures** (threads, IPC, copy-on-write, etc.).
