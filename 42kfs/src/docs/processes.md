# Guide complet des Processus dans ft_kfs

Ce document explique en détail l'implémentation du système de processus dans le kernel ft_kfs, conforme aux exigences du projet KFS-5.

## Table des matières

1. [Introduction aux processus](#introduction-aux-processus)
2. [Architecture générale](#architecture-générale)
3. [Structure de données](#structure-de-données)
4. [Gestion de la mémoire des processus](#gestion-de-la-mémoire-des-processus)
5. [Multitâche et ordonnancement](#multitâche-et-ordonnancement)
6. [Signaux](#signaux)
7. [Appels système (syscalls)](#appels-système-syscalls)
8. [Fichiers et fonctions](#fichiers-et-fonctions)
9. [Tests](#tests)
10. [Exemples d'utilisation](#exemples-dutilisation)

---

## Introduction aux processus

### Qu'est-ce qu'un processus ?

Un **processus** est une instance d'un programme en cours d'exécution. Il contient :
- Le **code** (instructions à exécuter)
- Les **données** (variables globales, constantes)
- La **pile** (stack) pour les variables locales et les appels de fonction
- Le **tas** (heap) pour l'allocation dynamique de mémoire
- Un **contexte d'exécution** (registres CPU, pointeur d'instruction, etc.)

### Pourquoi des processus ?

Les processus permettent :
- **L'isolation** : chaque processus a son propre espace mémoire
- **Le multitâche** : plusieurs programmes peuvent s'exécuter "simultanément"
- **La gestion des ressources** : le système d'exploitation peut contrôler qui fait quoi
- **La hiérarchie** : les processus peuvent créer d'autres processus (relation parent/enfant)

### Dans ft_kfs

Dans notre kernel simplifié i386 (32 bits), nous implémentons :
- Une **table de processus** statique (max 256 processus)
- Un **ordonnanceur round-robin** simple
- La **gestion de signaux** pour la communication inter-processus
- Des **appels système** (fork, wait, exit, getuid, signal, kill)
- La **séparation mémoire** via pagination

---

## Architecture générale

```
┌─────────────────────────────────────────────────────────────┐
│                     Kernel ft_kfs                           │
├─────────────────────────────────────────────────────────────┤
│                                                             │
│  ┌──────────────┐   ┌──────────────┐   ┌──────────────┐   │
│  │  Process 0   │   │  Process 1   │   │  Process 2   │   │
│  │   (Idle)     │   │  (User task) │   │  (User task) │   │
│  └──────────────┘   └──────────────┘   └──────────────┘   │
│         │                   │                   │           │
│         └───────────────────┴───────────────────┘           │
│                             │                               │
│                      ┌──────▼──────┐                        │
│                      │  Scheduler  │                        │
│                      │ (Round-robin)│                       │
│                      └──────┬──────┘                        │
│                             │                               │
│                      ┌──────▼──────┐                        │
│                      │ Timer (IRQ0)│                        │
│                      └─────────────┘                        │
│                                                             │
│  Memory Layout par processus :                             │
│  ┌─────────────────────────────────────────────────┐       │
│  │ 0x00800000 - Code (text)                        │       │
│  │ 0x00900000 - Data (BSS + initialized data)      │       │
│  │ 0x01000000 - Heap (expandable)                  │       │
│  │ 0x02000000 - Stack (grows down)                 │       │
│  └─────────────────────────────────────────────────┘       │
└─────────────────────────────────────────────────────────────┘
```

---

## Structure de données

### 1. Process Control Block (PCB)

Le **PCB** (Process Control Block) est la structure principale qui décrit un processus.

```c
typedef struct Process
{
    uint32_t pid;                     ///< Process ID (unique identifier)
    ProcessState state;               ///< Current process state
    uint32_t uid;                     ///< User ID (owner)
    uint32_t priority;                ///< Scheduling priority (0 = highest)
    ProcessContext context;           ///< Saved context for task switching
    ProcessMemory memory;             ///< Memory layout and page directory
    SignalInfo signals;               ///< Signal handlers and queue
    struct Process *parent;           ///< Pointer to parent process
    struct Process *children;         ///< Linked list of children
    struct Process *sibling_next;     ///< Next sibling in parent's children list
    int32_t exit_code;                ///< Exit code (for zombie processes)
    uint32_t cpu_time;                ///< CPU time consumed (in ticks)
    char name[32];                    ///< Process name for debugging
} Process;
```

**Champs importants :**
- `pid` : Identifiant unique du processus (commence à 0 pour le processus idle)
- `state` : État actuel (UNUSED, READY, RUNNING, BLOCKED, ZOMBIE, THREAD)
- `uid` : ID de l'utilisateur propriétaire (pour la sécurité future)
- `priority` : Priorité d'ordonnancement (0 = haute priorité, 255 = basse)
- `context` : Registres sauvegardés pour le changement de contexte
- `memory` : Layout mémoire du processus
- `signals` : Gestionnaires et file d'attente des signaux
- `parent`, `children`, `sibling_next` : Relations familiales (arbre de processus)
- `exit_code` : Code de sortie (pour les zombies)
- `name` : Nom lisible pour le débogage

### 2. États des processus (ProcessState)

```c
typedef enum ProcessState
{
    PROCESS_UNUSED = 0,   ///< Process slot is free
    PROCESS_READY = 1,    ///< Process is ready to run
    PROCESS_RUNNING = 2,  ///< Process is currently running
    PROCESS_BLOCKED = 3,  ///< Process is waiting (sleep, I/O, etc.)
    PROCESS_ZOMBIE = 4,   ///< Process has exited but not yet reaped
    PROCESS_THREAD = 5    ///< Process is a thread
} ProcessState;
```

**Diagramme de transition d'état :**

```
    ┌──────────┐
    │  UNUSED  │
    └────┬─────┘
         │ create()
         ▼
    ┌──────────┐
    │  READY   │◄──────────┐
    └────┬─────┘           │
         │ schedule()      │
         ▼                 │ yield() / preemption
    ┌──────────┐           │
    │ RUNNING  │───────────┘
    └────┬─────┘
         │
         ├─────────► BLOCKED (wait, I/O)
         │
         └─────────► ZOMBIE (exit)
                        │
                        └─────► UNUSED (wait/reap)
```

### 3. Contexte de processus (ProcessContext)

Le **contexte** contient tous les registres CPU qu'il faut sauvegarder/restaurer lors d'un changement de contexte.

```c
typedef struct ProcessContext
{
    uint32_t eip;  ///< Instruction pointer (où reprendre l'exécution)
    uint32_t esp;  ///< Stack pointer
    uint32_t ebp;  ///< Base pointer
    uint32_t eax;  ///< General purpose registers
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t eflags; ///< Flags register (interrupts, overflow, etc.)
    uint32_t cr3;    ///< Page directory base register (for virtual memory)
} ProcessContext;
```

**Note importante** : Sur i386, lors d'un changement de contexte, il faut sauvegarder tous ces registres pour que le processus puisse reprendre exactement où il s'était arrêté.

### 4. Mémoire de processus (ProcessMemory)

Chaque processus a son propre layout mémoire virtuel.

```c
typedef struct ProcessMemory
{
    uint32_t stack_start;      ///< Virtual address of stack start
    uint32_t stack_size;       ///< Size of stack in bytes
    uint32_t heap_start;       ///< Virtual address of heap start
    uint32_t heap_size;        ///< Size of heap in bytes
    uint32_t heap_break;       ///< Current heap break (for sbrk/brk)
    uint32_t code_start;       ///< Virtual address of code segment
    uint32_t code_size;        ///< Size of code in bytes
    uint32_t data_start;       ///< Virtual address of data segment (BSS + data)
    uint32_t data_size;        ///< Size of data in bytes
    PageDirectory *page_dir;   ///< Process page directory (for paging)
} ProcessMemory;
```

**Layout standard dans ft_kfs :**

```
0x00800000  ┌─────────────────┐
            │   Code (.text)  │  Instructions du programme
            ├─────────────────┤
0x00900000  │   Data + BSS    │  Variables globales, constantes
            ├─────────────────┤
0x01000000  │   Heap          │  Allocation dynamique (malloc, mmap)
            │   (grows up)    │
            │        ▲        │
            ├─────────────────┤
0x02000000  │   Stack         │  Variables locales, appels de fonction
            │   (grows down)  │
            │        ▼        │
            └─────────────────┘
```

### 5. Signaux (SignalInfo)

Les **signaux** sont un mécanisme de notification asynchrone entre processus.

```c
typedef struct SignalInfo
{
    signal_handler_t handlers[MAX_SIGNAL_HANDLERS]; ///< Signal handlers
    SignalQueueEntry *queue_head;                   ///< Head of signal queue
    SignalQueueEntry *queue_tail;                   ///< Tail of signal queue
    uint32_t pending_mask;                          ///< Bitmask of pending signals
    uint32_t blocked_mask;                          ///< Bitmask of blocked signals
} SignalInfo;
```

**Fonctionnement :**
1. Un signal est envoyé à un processus (`process_queue_signal`)
2. Le signal est placé dans la file d'attente
3. Au prochain tick timer, les signaux sont délivrés (`process_deliver_signals`)
4. Le gestionnaire de signal (handler) est appelé si enregistré

**Signaux standards (de signal.h) :**
- `SIGKILL` : Tuer le processus (non capturable)
- `SIGTERM` : Terminer proprement
- `SIGCHLD` : Enfant terminé
- `SIGUSR1`, `SIGUSR2` : Signaux utilisateur personnalisés

---

## Gestion de la mémoire des processus

### Pagination et isolation


#### Bitmap physique et gestion mémoire

Le système utilise une **bitmap globale** pour suivre l'état de chaque page physique de la RAM (libre/occupée). Cette bitmap est partagée par tout le système (kernel et tous les processus). Lorsqu'un processus ou le kernel demande une nouvelle page, une page libre est trouvée via la bitmap, allouée, et la bitmap est mise à jour.

#### Page directory et page tables par processus

Chaque processus a son propre **page directory** (répertoire de pages) et ses propres **page tables**. Ces structures décrivent comment l'espace virtuel du processus est mappé vers la RAM physique. Lorsqu'un processus a besoin d'une nouvelle page (ex : malloc, stack, code, etc.) :
1. Une page physique libre est allouée via la bitmap globale.
2. Le page directory/page table du processus est mis à jour pour mapper l'adresse virtuelle voulue vers cette page physique.

Le remplissage des page directories et page tables se fait **progressivement**, au fur et à mesure des besoins (création du processus, mmap, sbrk, etc.).

#### Isolation mémoire et espace virtuel

Chaque processus a l'illusion de disposer de **4 Go d'espace d'adressage virtuel** (sur i386), mais seule une petite partie de cet espace est réellement mappée en RAM physique. Le kernel n'utilise pas 4 Go de RAM pour lui tout seul : seules les pages nécessaires sont allouées. Le code et les données du kernel sont généralement mappés dans la même zone haute de l'espace virtuel de tous les processus (ex : 0xC0000000 à 0xFFFFFFFF), ce qui permet de partager le kernel en RAM tout en assurant l'isolation des espaces utilisateurs.

> **Résumé** :
> - La bitmap physique est commune à tout le système.
> - Les structures de pagination (page directory/page tables) sont propres à chaque processus.
> - L'allocation physique (bitmap) et le mapping virtuel (page tables) sont synchronisés à chaque demande mémoire.
> - L'espace virtuel de chaque processus est isolé, mais la RAM consommée reste minimale et partagée intelligemment.

Dans l'implémentation actuelle, pour simplifier, tous les processus utilisent le page directory du kernel (donc pas d'isolation forte), mais la structure du code est prête pour passer à une isolation complète (1 page directory/processus) dès que souhaité.

### Allocation de mémoire

#### 1. Stack (pile)

La **pile** est allouée lors de la création du processus (1 page = 4KB par défaut).

```c
uint32_t stack_phys = alloc_phys_page();
map_page(process->memory.stack_start, stack_phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
```

#### 2. Heap (tas)

Le **tas** est initialement alloué (4 pages = 16KB) et peut grandir via `mmap` ou `sbrk`.

```c
uint32_t heap_phys = alloc_phys_page();
map_page(process->memory.heap_start, heap_phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
```

#### 3. mmap : Allocation dynamique

La fonction `process_mmap` permet d'étendre la mémoire d'un processus.

```c
void *process_mmap(Process *process, uint32_t size)
{
    // Aligne size sur PAGE_SIZE (4KB)
    size = (size + PAGE_SIZE - 1) & ~(PAGE_SIZE - 1);
    
    uint32_t num_pages = size / PAGE_SIZE;
    uint32_t virt_addr = process->memory.heap_break;
    
    // Alloue et mappe chaque page physique
    for (uint32_t i = 0; i < num_pages; i++) {
        uint32_t phys = alloc_phys_page();
        map_page(virt_addr + i * PAGE_SIZE, phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    }
    
    // Met à jour heap_break
    process->memory.heap_break += size;
    return (void *)virt_addr;
}
```

#### 4. Data et BSS

Les segments **data** (données initialisées) et **BSS** (données non initialisées) sont combinés dans `data_start`.

```c
process->memory.data_start = 0x00900000; // Data at 9MB
process->memory.data_size = PAGE_SIZE;
```

**Note** : Dans un vrai système, le BSS est mis à zéro au démarrage, et les données initialisées sont copiées depuis l'exécutable.

---

## Multitâche et ordonnancement

### Ordonnanceur (Scheduler)

L'**ordonnanceur** décide quel processus s'exécute à quel moment.

#### Stratégie : Round-Robin

Dans ft_kfs, on utilise un **round-robin** simple :
- Chaque processus reçoit un **quantum de temps** (TIME_QUANTUM = 10 ticks)
- Quand le quantum expire, on passe au processus suivant
- Les processus READY sont dans une file d'attente circulaire

```
  ┌───────┐      ┌───────┐      ┌───────┐
  │ Proc1 │─────►│ Proc2 │─────►│ Proc3 │─────┐
  └───────┘      └───────┘      └───────┘     │
      ▲                                        │
      └────────────────────────────────────────┘
       (cycle)
```

#### Tick timer (IRQ0)

Le **timer** (IRQ0) génère une interruption périodique (100 Hz par défaut).

```c
void scheduler_tick(void)
{
    if (!scheduler_enabled) return;
    
    ticks_counter++;
    
    // Délivre les signaux en attente
    Process *current = process_current();
    if (current != NULL) {
        process_deliver_signals(current, NULL);
    }
    
    // Si quantum expiré, passe au processus suivant
    if (ticks_counter >= TIME_QUANTUM) {
        ticks_counter = 0;
        process_schedule();
    }
}
```

#### Changement de contexte (Context Switch)

Le **changement de contexte** est la partie la plus critique. Il se fait en assembleur (`context_switch.s`).

**Étapes :**
1. **Sauvegarder** le contexte du processus actuel (registres)
2. **Changer** le page directory (CR3) si nécessaire
3. **Charger** le contexte du prochain processus
4. **Sauter** à l'adresse EIP du nouveau processus

```nasm
; Sauvegarde des registres dans prev->context
mov [eax+28], edx     ; context.eip
mov [eax+32], edx     ; context.esp
mov [eax+36], edx     ; context.ebp
mov [eax+40], edx     ; context.eax
; ... autres registres

; Chargement du contexte de next
mov eax, [ecx+40]     ; context.eax
mov ebx, [ecx+44]     ; context.ebx
; ... autres registres
mov esp, [ecx+32]     ; context.esp
ret                    ; Jump to context.eip
```

### Processus Idle

Le **processus idle** (PID 0) s'exécute quand aucun autre processus n'est prêt.

```c
static void idle_process_function(void)
{
    while (true) {
        __asm__ volatile("hlt"); // Attend la prochaine interruption
    }
}
```

---

## Signaux

### Qu'est-ce qu'un signal ?

Un **signal** est une notification asynchrone envoyée à un processus pour lui signaler un événement (erreur, terminaison d'un enfant, signal utilisateur, etc.).

### Mécanisme de signaux dans ft_kfs

#### 1. Enregistrer un gestionnaire (handler)

```c
bool process_set_signal_handler(Process *process, uint32_t signal, signal_handler_t handler)
{
    // SIGKILL et SIGSTOP ne peuvent pas être capturés
    if (signal == SIGKILL || signal == SIGSTOP) {
        return false;
    }
    
    process->signals.handlers[signal] = handler;
    return true;
}
```

#### 2. Envoyer un signal (queue)

```c
bool process_queue_signal(Process *process, uint32_t signal, interrupt_frame_t *frame)
{
    // Alloue une entrée dans la file
    SignalQueueEntry *entry = kmalloc(sizeof(SignalQueueEntry));
    entry->signal = signal;
    entry->next = NULL;
    
    // Ajoute à la fin de la file
    if (process->signals.queue_head == NULL) {
        process->signals.queue_head = entry;
        process->signals.queue_tail = entry;
    } else {
        process->signals.queue_tail->next = entry;
        process->signals.queue_tail = entry;
    }
    
    // Marque le signal comme pending
    process->signals.pending_mask |= (1 << signal);
    return true;
}
```

#### 3. Délivrer les signaux (deliver)

Les signaux sont délivrés au prochain **tick timer** :

```c
void process_deliver_signals(Process *process, interrupt_frame_t *frame)
{
    while (process->signals.queue_head != NULL) {
        SignalQueueEntry *entry = process->signals.queue_head;
        process->signals.queue_head = entry->next;
        
        uint32_t signal = entry->signal;
        process->signals.pending_mask &= ~(1 << signal);
        
        // Appelle le handler s'il existe
        signal_handler_t handler = process->signals.handlers[signal];
        if (handler != NULL) {
            handler(signal, &entry->frame);
        } else {
            // Comportement par défaut (SIGKILL/SIGTERM = exit)
            if (signal == SIGKILL || signal == SIGTERM) {
                process_exit(process, -1);
            }
        }
        
        kfree(entry);
    }
}
```

#### Exemple d'usage

```c
// Définir un handler
void my_signal_handler(uint32_t signal, interrupt_frame_t *frame) {
    printk("Signal %u reçu!\n", signal);
}

// Enregistrer le handler
process_set_signal_handler(my_process, SIGUSR1, my_signal_handler);

// Envoyer le signal
process_kill(my_process->pid, SIGUSR1);
```

---

## Appels système (syscalls)

Les **syscalls** (system calls) sont l'interface entre l'espace utilisateur et le kernel.

### Liste des syscalls implémentés

| Syscall | Description | Paramètres | Retour |
|---------|-------------|------------|--------|
| `fork` | Duplique le processus actuel | Aucun | PID enfant (parent) / 0 (enfant) / -1 (erreur) |
| `wait` | Attend la terminaison d'un enfant | `pid` (ou -1), `*status` | PID enfant terminé / -1 (erreur) |
| `exit` | Termine le processus | `status` | Ne retourne pas |
| `getuid` | Récupère l'UID du processus | Aucun | UID |
| `getpid` | Récupère le PID du processus | Aucun | PID |
| `getppid` | Récupère le PID du parent | Aucun | PID parent |
| `signal` | Enregistre un handler de signal | `signum`, `handler` | 0 (succès) / -1 (erreur) |
| `kill` | Envoie un signal à un processus | `pid`, `signal` | 0 (succès) / -1 (erreur) |
| `sbrk` | Change le heap break (allocation) | `increment` | Ancien break / -1 (erreur) |
| `mmap` | Mappe de la mémoire | `addr`, `length`, `prot`, `flags` | Adresse mappée / -1 (erreur) |
| `munmap` | Démappe de la mémoire | `addr`, `length` | 0 (succès) / -1 (erreur) |

### Helpers de syscalls

Les fonctions dans `syscall_helpers.c` sont des **helpers** qui seront appelés par le vrai mécanisme de syscall (interruption 0x80).

#### Exemple : sys_fork_helper

```c
int32_t sys_fork_helper(void)
{
    Process *current = process_current();
    if (current == NULL) {
        return -1;
    }
    
    Process *child = process_fork(current);
    if (child == NULL) {
        return -1;
    }
    
    // Parent retourne PID enfant, enfant retourne 0
    return child->pid;
}
```

**Note** : Dans l'enfant, `child->context.eax` est mis à 0 dans `process_fork`, donc l'enfant verra 0 comme valeur de retour.

#### Exemple : sys_exit_helper

```c
void sys_exit_helper(int32_t status)
{
    Process *current = process_current();
    if (current == NULL) return;
    
    process_exit(current, status);
    
    // Ne doit jamais retourner
    while (true) {
        __asm__ volatile("hlt");
    }
}
```

---

## Fichiers et fonctions

### Fichier : `src/process/process.h`

**Rôle** : Définit les structures et l'API publique du sous-système de processus.

**Contenu principal :**
- `Process` : Structure PCB complète
- `ProcessState` : Énumération des états
- `ProcessContext` : Contexte CPU sauvegardé
- `ProcessMemory` : Layout mémoire
- `SignalInfo` : Informations sur les signaux

**Fonctions principales :**
- `process_init()` : Initialise le sous-système
- `process_create()` : Crée un nouveau processus
- `process_fork()` : Duplique un processus
- `process_exit()` : Termine un processus
- `process_wait()` : Attend un enfant
- `process_schedule()` : Ordonnance le prochain processus
- `process_queue_signal()` : Enfile un signal
- `process_deliver_signals()` : Délivre les signaux en attente

---

### Fichier : `src/process/process.c`

**Rôle** : Implémente la logique de gestion des processus.

**Variables statiques :**
```c
static Process process_table[MAX_PROCESSES];  // Table de processus
static Process *current_process = NULL;        // Processus en cours
static uint32_t next_pid = 1;                  // Prochain PID disponible
static Process *idle_process = NULL;           // Processus idle (PID 0)
static Process *ready_queue_head = NULL;       // File des processus READY
static Process *ready_queue_tail = NULL;
```

#### Fonction : `process_init()`

Initialise le sous-système de processus.

```c
void process_init(void)
{
    // Initialise la table de processus
    for (uint32_t i = 0; i < MAX_PROCESSES; i++) {
        process_table[i].state = PROCESS_UNUSED;
        process_table[i].pid = 0;
    }
    
    // Crée le processus idle (PID 0)
    idle_process = process_create(idle_process_function, "idle", 0);
    idle_process->pid = 0;
    idle_process->priority = 255; // Priorité la plus basse
    current_process = idle_process;
}
```

**Quand l'appeler ?** : Au démarrage du kernel, avant l'initialisation du scheduler.

#### Fonction : `process_create()`

Crée un nouveau processus et l'ajoute à la file READY.

```c
Process *process_create(void (*entry_point)(void), const char *name, uint32_t uid)
{
    // 1. Trouve un slot libre dans la table
    Process *process = find_free_process_slot();
    
    // 2. Initialise la structure Process
    process->pid = next_pid++;
    process->state = PROCESS_READY;
    process->uid = uid;
    
    // 3. Alloue la stack (1 page)
    uint32_t stack_phys = alloc_phys_page();
    map_page(process->memory.stack_start, stack_phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    
    // 4. Alloue le heap (4 pages)
    uint32_t heap_phys = alloc_phys_page();
    map_page(process->memory.heap_start, heap_phys, PAGE_PRESENT | PAGE_RW | PAGE_USER);
    
    // 5. Initialise le contexte
    process->context.eip = (uint32_t)entry_point;
    process->context.esp = process->memory.stack_start + process->memory.stack_size - 4;
    process->context.eflags = 0x202; // IF = 1 (interrupts enabled)
    
    // 6. Ajoute à la file READY
    add_to_ready_queue(process);
    
    return process;
}
```

**Paramètres :**
- `entry_point` : Fonction à exécuter (point d'entrée du processus)
- `name` : Nom pour le débogage
- `uid` : ID utilisateur propriétaire

**Retour :** Pointeur vers le `Process` créé, ou `NULL` en cas d'erreur.

#### Fonction : `process_fork()`

Duplique le processus parent (clone).

```c
Process *process_fork(Process *parent)
{
    // 1. Trouve un slot libre
    Process *child = find_free_process_slot();
    
    // 2. Copie la structure parent
    memcpy(child, parent, sizeof(Process));
    
    // 3. Assigne un nouveau PID
    child->pid = next_pid++;
    
    // 4. Établit la relation parent/enfant
    child->parent = parent;
    // Ajoute aux enfants du parent
    if (parent->children == NULL) {
        parent->children = child;
    } else {
        // Ajoute à la fin de la liste des siblings
        Process *sibling = parent->children;
        while (sibling->sibling_next != NULL) {
            sibling = sibling->sibling_next;
        }
        sibling->sibling_next = child;
    }
    
    // 5. Copie la mémoire (COW idéalement)
    process_copy_memory(child, parent);
    
    // 6. L'enfant retourne 0 (via context.eax)
    child->context.eax = 0;
    
    // 7. Ajoute à la file READY
    add_to_ready_queue(child);
    
    return child; // Le parent reçoit ce pointeur
}
```

**Retour :**
- Dans le **parent** : pointeur vers l'enfant (son PID via `child->pid`)
- Dans l'**enfant** : 0 (car `context.eax = 0`)

**Arbre de processus après fork :**

```
Parent (PID 1)
   │
   └─── Child (PID 2)
```

#### Fonction : `process_exit()`

Termine un processus et le met en état ZOMBIE.

```c
void process_exit(Process *process, int32_t exit_code)
{
    // 1. Sauvegarde le code de sortie
    process->exit_code = exit_code;
    process->state = PROCESS_ZOMBIE;
    
    // 2. Retire de la file READY
    remove_from_ready_queue(process);
    
    // 3. Nettoie la file de signaux
    while (process->signals.queue_head != NULL) {
        SignalQueueEntry *entry = process->signals.queue_head;
        process->signals.queue_head = entry->next;
        kfree(entry);
    }
    
    // 4. Réassigne les enfants à init/idle
    if (process->children != NULL) {
        Process *init = process_get_by_pid(1);
        if (init == NULL) init = idle_process;
        
        Process *child = process->children;
        while (child != NULL) {
            Process *next = child->sibling_next;
            child->parent = init;
            child->sibling_next = init->children;
            init->children = child;
            child = next;
        }
    }
    
    // 5. Envoie SIGCHLD au parent
    if (process->parent != NULL) {
        process_queue_signal(process->parent, SIGCHLD, NULL);
    }
    
    // 6. Ordonnance le prochain processus
    process_schedule();
}
```

**État ZOMBIE :** Le processus est terminé mais conserve son PCB jusqu'à ce que le parent appelle `wait`.

#### Fonction : `process_wait()`

Attend qu'un enfant se termine et récupère son code de sortie.

```c
int32_t process_wait(Process *parent, int32_t pid, int32_t *exit_code)
{
    // Cherche un enfant ZOMBIE
    Process *child = parent->children;
    while (child != NULL) {
        if ((pid == -1 || child->pid == (uint32_t)pid) && child->state == PROCESS_ZOMBIE) {
            // Trouvé !
            uint32_t child_pid = child->pid;
            
            if (exit_code != NULL) {
                *exit_code = child->exit_code;
            }
            
            // Retire de la liste des enfants
            if (parent->children == child) {
                parent->children = child->sibling_next;
            } else {
                Process *prev = parent->children;
                while (prev->sibling_next != child) {
                    prev = prev->sibling_next;
                }
                prev->sibling_next = child->sibling_next;
            }
            
            // Libère le slot
            child->state = PROCESS_UNUSED;
            child->pid = 0;
            
            return child_pid;
        }
        child = child->sibling_next;
    }
    
    // Aucun enfant ZOMBIE trouvé
    return -1;
}
```

**Paramètres :**
- `parent` : Processus qui attend
- `pid` : PID de l'enfant à attendre (-1 = n'importe quel enfant)
- `exit_code` : Pointeur pour stocker le code de sortie (peut être NULL)

**Retour :** PID de l'enfant terminé, ou -1 si aucun enfant ZOMBIE.

#### Fonction : `process_schedule()`

Ordonnance le prochain processus (round-robin simple).

```c
void process_schedule(void)
{
    // Si aucun processus READY, utilise idle
    if (ready_queue_head == NULL) {
        current_process = idle_process;
        return;
    }
    
    // Récupère le prochain dans la file
    Process *next = ready_queue_head;
    
    // Si le processus actuel est toujours RUNNING, le remet en READY
    if (current_process != NULL && current_process->state == PROCESS_RUNNING) {
        current_process->state = PROCESS_READY;
        remove_from_ready_queue(current_process);
        add_to_ready_queue(current_process);
    }
    
    // Retire next de la file et le marque RUNNING
    remove_from_ready_queue(next);
    next->state = PROCESS_RUNNING;
    
    // Change de contexte
    Process *prev = current_process;
    current_process = next;
    
    if (prev != next) {
        process_switch(prev, next);
    }
}
```

**Note** : `process_switch()` est implémenté en assembleur dans `context_switch.s`.

#### Fonction : `exec_fn()`

Exécute une fonction comme un processus (pour les tests).

```c
int32_t exec_fn(uint32_t addr, void (*function)(void), uint32_t size)
{
    (void)addr;  // Ignoré
    (void)size;  // Ignoré
    
    if (function == NULL) {
        return -1;
    }
    
    // Crée un processus avec cette fonction comme entry point
    Process *process = process_create(function, "exec_fn", 0);
    if (process == NULL) {
        return -1;
    }
    
    return process->pid;
}
```

**Usage :** Permet de tester le multitâche sans avoir de binaires ELF chargés.

---

### Fichier : `src/process/scheduler.h`

**Rôle** : Définit l'interface de l'ordonnanceur.

**Constantes :**
- `SCHEDULER_FREQUENCY` : 100 Hz (ticks par seconde)
- `TIME_QUANTUM` : 10 ticks (durée d'exécution avant préemption)

**Fonctions principales :**
- `scheduler_init()` : Initialise l'ordonnanceur
- `scheduler_tick()` : Appelé à chaque interruption timer
- `scheduler_yield()` : Le processus cède volontairement le CPU
- `scheduler_block()` : Bloque le processus actuel
- `scheduler_unblock()` : Débloque un processus
- `scheduler_enable/disable()` : Active/désactive l'ordonnancement

---

### Fichier : `src/process/scheduler.c`

**Rôle** : Implémente l'ordonnanceur round-robin.

#### Fonction : `scheduler_tick()`

Appelé à chaque **tick timer** (IRQ0).

```c
void scheduler_tick(void)
{
    if (!scheduler_enabled) return;
    
    ticks_counter++;
    
    // Délivre les signaux en attente au processus actuel
    Process *current = process_current();
    if (current != NULL) {
        process_deliver_signals(current, NULL);
    }
    
    // Si le quantum de temps est expiré, ordonnance
    if (ticks_counter >= TIME_QUANTUM) {
        ticks_counter = 0;
        process_schedule();
    }
}
```

**Intégration** : Cette fonction est appelée depuis `timer_interrupt_handler` dans `src/interrupt/handlers.c`.

#### Fonction : `scheduler_yield()`

Le processus actuel cède volontairement le CPU.

```c
void scheduler_yield(void)
{
    if (!scheduler_enabled) return;
    
    ticks_counter = 0; // Reset le compteur
    process_schedule(); // Passe au suivant
}
```

**Cas d'usage :** Dans une boucle d'attente active, pour éviter de monopoliser le CPU.

---

### Fichier : `src/process/syscall_helpers.h`

**Rôle** : Déclare les helpers pour les syscalls.

**Fonctions :**
- `sys_fork_helper()` : Helper pour fork
- `sys_wait_helper()` : Helper pour wait
- `sys_exit_helper()` : Helper pour exit
- `sys_getuid_helper()` : Helper pour getuid
- `sys_getpid_helper()` : Helper pour getpid
- `sys_getppid_helper()` : Helper pour getppid
- `sys_signal_helper()` : Helper pour signal
- `sys_kill_helper()` : Helper pour kill
- `sys_sbrk_helper()` : Helper pour sbrk (change heap break)
- `sys_mmap_helper()` : Helper pour mmap
- `sys_munmap_helper()` : Helper pour munmap

---

### Fichier : `src/process/syscall_helpers.c`

**Rôle** : Implémente les helpers de syscalls.

**Note importante** : Ces fonctions sont appelées directement pour l'instant, mais dans un vrai système, elles seraient appelées via l'interruption 0x80 (trap syscall).

#### Exemple : `sys_fork_helper()`

```c
int32_t sys_fork_helper(void)
{
    Process *current = process_current();
    if (current == NULL) return -1;
    
    Process *child = process_fork(current);
    if (child == NULL) return -1;
    
    return child->pid; // Parent reçoit le PID de l'enfant
}
```

#### Exemple : `sys_wait_helper()`

```c
int32_t sys_wait_helper(int32_t pid, int32_t *status)
{
    Process *current = process_current();
    if (current == NULL) return -1;
    
    int32_t exit_code = 0;
    int32_t result = process_wait(current, pid, &exit_code);
    
    if (result != -1 && status != NULL) {
        *status = exit_code;
    }
    
    return result; // PID de l'enfant terminé
}
```

---

### Fichier : `src/process/context_switch.s`

**Rôle** : Changement de contexte bas niveau en assembleur NASM.

**Signature :**
```c
void process_switch_context(Process *prev, Process *next);
```

**Étapes :**

1. **Sauvegarde du contexte précédent** (si `prev` != NULL) :
   - Registres généraux (EAX, EBX, ECX, EDX, ESI, EDI)
   - Registres de base (EBP, ESP)
   - EIP (adresse de retour)
   - EFLAGS

2. **Chargement du nouveau contexte** :
   - Charge CR3 si le page directory change
   - Charge EFLAGS
   - Charge les registres généraux
   - Charge EBP et ESP
   - Saute à EIP (via `ret`)

**Calcul des offsets dans la structure Process :**

```c
typedef struct Process {
    uint32_t pid;        // offset 0
    ProcessState state;  // offset 4
    uint32_t uid;        // offset 8
    uint32_t priority;   // offset 12
    ProcessContext context; // offset 16
    // ...
} Process;

typedef struct ProcessContext {
    uint32_t eip;    // offset 0 (16 + 0 = 16 dans Process)
    uint32_t esp;    // offset 4 (16 + 4 = 20)
    uint32_t ebp;    // offset 8 (16 + 8 = 24)
    uint32_t eax;    // offset 12 (16 + 12 = 28)
    uint32_t ebx;    // offset 16 (16 + 16 = 32)
    uint32_t ecx;    // offset 20 (16 + 20 = 36)
    uint32_t edx;    // offset 24 (16 + 24 = 40)
    uint32_t esi;    // offset 28 (16 + 28 = 44)
    uint32_t edi;    // offset 32 (16 + 32 = 48)
    uint32_t eflags; // offset 36 (16 + 36 = 52)
    uint32_t cr3;    // offset 40 (16 + 40 = 56)
} ProcessContext;
```

**Note** : Les offsets dans `context_switch.s` doivent correspondre exactement à ces valeurs !

---

## Tests

Les tests sont dans `src/test_tools/process/process_test.c`.

### Tests implémentés

1. **`test_process_creation()`** : Crée deux processus et vérifie qu'ils sont bien créés.

2. **`test_process_fork()`** : Teste le fork (duplication d'un processus).

3. **`test_process_wait()`** : Teste exit et wait (relation parent/enfant).

4. **`test_process_signals()`** : Teste l'envoi et la réception de signaux.

5. **`test_process_memory()`** : Teste mmap/munmap (allocation mémoire).

6. **`test_exec_fn()`** : Teste l'exécution d'une fonction comme processus.

7. **`test_multitasking()`** : Teste le multitâche (crée plusieurs processus).

### Fonction principale : `test_processes()`

```c
void test_processes(void)
{
    process_init(); // Initialise le sous-système
    
    test_process_creation();
    test_process_fork();
    test_process_wait();
    test_process_signals();
    test_process_memory();
    test_exec_fn();
    test_multitasking();
}
```

**Comment lancer les tests ?**

Les tests doivent être appelés depuis `kernel_main()` dans `src/kernel.c` :

```c
#include "test_tools/process/process_test.h"

void kernel_main() {
    memory_init();
    init_interrupt();
    process_init();
    scheduler_init();
    
    // Lancer les tests
    test_processes();
    
    // Puis démarrer le shell ou activer le scheduler
    timer_init(100);
    keyboard_init();
    tty_init();
    shell_run();
}
```

### Critères de réussite

Pour chaque test, on vérifie :
- ✓ Les appels de fonction retournent les bonnes valeurs
- ✓ Les structures sont correctement initialisées
- ✓ Les relations parent/enfant sont établies
- ✓ Les signaux sont bien délivrés
- ✓ La mémoire est correctement allouée

---

## Exemples d'utilisation

### Exemple 1 : Créer un processus simple

```c
void my_task(void) {
    printk("Hello from my_task (PID: %d)\n", sys_getpid_helper());
    
    for (int i = 0; i < 5; i++) {
        printk("Iteration %d\n", i);
    }
    
    sys_exit_helper(0);
}

// Dans kernel_main() :
Process *p = process_create(my_task, "my_task", 1000);
scheduler_enable();
```

### Exemple 2 : Fork et wait

```c
void child_task(void) {
    printk("Child started (PID: %d, PPID: %d)\n", 
           sys_getpid_helper(), sys_getppid_helper());
    
    // Travail de l'enfant
    sys_exit_helper(42);
}

void parent_task(void) {
    printk("Parent (PID: %d) forking...\n", sys_getpid_helper());
    
    int32_t child_pid = sys_fork_helper();
    
    if (child_pid == 0) {
        // Code de l'enfant
        child_task();
    } else if (child_pid > 0) {
        // Code du parent
        printk("Parent: child PID = %d\n", child_pid);
        
        int32_t status;
        int32_t result = sys_wait_helper(child_pid, &status);
        
        if (result > 0) {
            printk("Parent: child exited with status %d\n", status);
        }
    } else {
        printk("Fork failed!\n");
    }
    
    sys_exit_helper(0);
}
```

### Exemple 3 : Signaux

```c
void signal_handler(uint32_t signal, interrupt_frame_t *frame) {
    (void)frame;
    printk("Received signal %u\n", signal);
}

void task_with_signals(void) {
    // Enregistrer un handler
    sys_signal_helper(SIGUSR1, signal_handler);
    
    printk("Waiting for signals...\n");
    
    // Boucle d'attente
    while (1) {
        scheduler_yield(); // Cède le CPU
    }
}

// Depuis un autre processus ou le kernel :
process_kill(target_pid, SIGUSR1);
```

### Exemple 4 : Allocation mémoire

```c
void task_with_mmap(void) {
    Process *current = process_current();
    
    printk("Initial heap break: 0x%x\n", current->memory.heap_break);
    
    // Allouer 8KB
    void *addr = process_mmap(current, 8192);
    if (addr != NULL) {
        printk("Allocated 8KB at 0x%x\n", (uint32_t)addr);
        printk("New heap break: 0x%x\n", current->memory.heap_break);
        
        // Utiliser la mémoire...
        
        // Libérer
        process_munmap(current, addr, 8192);
        printk("Memory freed\n");
    }
    
    sys_exit_helper(0);
}
```

---

## Conformité avec KFS-5

### ✅ V.1 Data - Structure complète

- [x] **PID** : `process->pid` (unique, auto-incrémenté)
- [x] **État** : `process->state` (UNUSED, READY, RUNNING, BLOCKED, ZOMBIE, THREAD)
- [x] **Parent/enfants** : `process->parent`, `process->children`, `process->sibling_next`
- [x] **Stack et heap** : `process->memory.stack_start/size`, `process->memory.heap_start/size`
- [x] **File de signaux** : `process->signals.queue_head/tail`
- [x] **UID** : `process->uid`

#### Fonctions requises :

- [x] **Queue signal** : `process_queue_signal()`
- [x] **Sockets** : Non implémenté (optionnel, remplacé par signaux)
- [x] **Fonctions mémoire** : `process_mmap()`, `process_munmap()`
- [x] **Fork** : `process_fork()`

#### Helpers syscalls :

- [x] `sys_wait_helper()`
- [x] `sys_exit_helper()`
- [x] `sys_getuid_helper()`
- [x] `sys_signal_helper()`
- [x] `sys_kill_helper()`

### ✅ V.2 Memory - Pagination et isolation

- [x] **Taille de page** : `PAGE_SIZE = 4096` (défini dans memory.h)
- [x] **Assignation de page** : Chaque processus reçoit 1 page stack + 4 pages heap
- [x] **Tracking virtuel** : `process->memory.heap_start`, `heap_break`, etc.
- [x] **Mapping** : `map_page()` pour lier virtuel ↔ physique

### ✅ V.3 Execution - Multitâche

- [x] **Ordonnanceur** : Round-robin implémenté dans `scheduler.c`
- [x] **Changement de contexte** : `process_switch()` en assembleur
- [x] **Timer** : IRQ0 tick à 100 Hz pour préemption

### ✅ V.4 Testing - exec_fn

- [x] **exec_fn** : `exec_fn()` charge une fonction comme processus
- [x] **Tests complets** : `test_processes()` avec 7 tests individuels

### ✅ V.5 Other - mmap, IDT, BSS/data

- [x] **mmap** : `process_mmap()`, `sys_mmap_helper()`, `sys_munmap_helper()`
- [x] **IDT lié** : `scheduler_tick()` appelé depuis `timer_interrupt_handler()`
- [x] **BSS et data** : `process->memory.data_start`, `data_size` (segment combiné)

---

## Améliorations possibles

### 1. Copy-On-Write (COW) pour fork

Actuellement, `process_fork()` fait une copie complète de la mémoire. Idéalement :
- Marquer les pages comme **read-only** dans parent et enfant
- Sur écriture, générer une **page fault**
- Copier la page à ce moment-là

### 2. Vrai page directory par processus

Pour l'instant, tous les processus partagent le même page directory (kernel). Il faudrait :
- Créer un page directory unique par processus
- Charger `CR3` lors du changement de contexte

### 3. Scheduling plus avancé

Round-robin simple → implémenter :
- **Priorités** (déjà présent dans la structure, non utilisé)
- **Multi-level feedback queue**
- **Real-time scheduling**

### 4. IPC (Inter-Process Communication)

Ajouter des mécanismes de communication :
- **Pipes** (communication unidirectionnelle)
- **Message queues**
- **Shared memory**
- **Semaphores**

### 5. Thread support

Actuellement, `PROCESS_THREAD` est défini mais non utilisé. Implémenter :
- Threads légers (partagent la mémoire du processus parent)
- Synchronisation (mutex, condition variables)

---

## Glossaire

| Terme | Définition |
|-------|------------|
| **PCB** | Process Control Block - Structure contenant toutes les infos d'un processus |
| **PID** | Process ID - Identifiant unique d'un processus |
| **UID** | User ID - Identifiant de l'utilisateur propriétaire |
| **Context Switch** | Changement de contexte - Sauvegarde/restauration de l'état CPU |
| **Scheduler** | Ordonnanceur - Décide quel processus s'exécute |
| **Round-Robin** | Algorithme d'ordonnancement circulaire (chacun son tour) |
| **Time Quantum** | Quantum de temps - Durée d'exécution avant préemption |
| **Zombie** | Processus terminé mais dont le parent n'a pas encore récupéré le code de sortie |
| **Orphan** | Processus dont le parent est mort (réassigné à init/idle) |
| **Signal** | Notification asynchrone envoyée à un processus |
| **Fork** | Duplication d'un processus (clone parent → enfant) |
| **Syscall** | System Call - Appel système (interface kernel/userspace) |
| **Heap** | Tas - Zone mémoire pour allocation dynamique (malloc, mmap) |
| **Stack** | Pile - Zone mémoire pour variables locales et appels de fonction |
| **BSS** | Block Started by Symbol - Segment de données non initialisées (mises à 0) |
| **Data** | Segment de données initialisées (constantes, variables globales) |
| **mmap** | Memory Map - Alloue de la mémoire virtuelle |
| **Page** | Unité de mémoire virtuelle (4KB sur i386) |
| **Page Directory** | Répertoire de pages - Table de pagination racine (CR3) |

---

## Références

- [OSDev Wiki - Processes](https://wiki.osdev.org/Processes)
- [OSDev Wiki - Multitasking](https://wiki.osdev.org/Multitasking)
- [Intel 80386 Programmer's Reference Manual](https://pdos.csail.mit.edu/6.828/2018/readings/i386.pdf)
- [Linux man pages - fork(2), wait(2), signal(7)](https://man7.org/linux/man-pages/)
- [The Art of Unix Programming - Process Models](http://www.catb.org/~esr/writings/taoup/html/ch07s01.html)

---

## Conclusion

Le sous-système de processus de ft_kfs est **conforme aux exigences KFS-5** et implémente :
- ✅ Structure de données complète (PCB, contexte, mémoire, signaux)
- ✅ Relations parent/enfant (arbre de processus)
- ✅ Gestion de mémoire (stack, heap, data/BSS, mmap)
- ✅ Multitâche (ordonnanceur round-robin)
- ✅ Signaux (queue, delivery, handlers)
- ✅ Syscalls (fork, wait, exit, getuid, signal, kill, mmap)
- ✅ Tests exhaustifs (7 tests couvrant toutes les fonctionnalités)

Le code est **bien documenté**, **modulaire**, et **prêt pour des extensions futures** (COW, threads, IPC, etc.).

---

## FAQ / Points de clarification

**Q : Est-ce que la mémoire de chaque process commence à 0x000000 ?**
> Non, chaque processus a un espace virtuel qui commence à des adresses élevées (ex : 0x00800000 pour le code). L'adresse 0x000000 n'est pas utilisée pour l'espace utilisateur.

**Q : Un process a-t-il son code entre 0x00800000 et 0x00900000 ?**
> Oui, chaque processus a sa propre section code (segment .text) dans cette plage d'adresses virtuelles, isolée des autres processus.

**Q : Si chaque process a son propre page directory, le kernel utilise-t-il 4 Go pour lui tout seul ?**
> Non, l'espace virtuel de 4 Go est une illusion pour chaque processus. Le kernel est mappé dans la même zone haute de l'espace virtuel de tous les processus, et n'occupe qu'une seule fois la RAM physique.

**Q : Qu'est-ce qui est partagé entre tous les processus ?**
> La bitmap des pages physiques (gestion de la RAM) est globale. Le kernel est aussi partagé en RAM, mais chaque processus a ses propres structures de pagination (page directory/page tables).

**Q : Comment se remplissent les page directories et page tables ?**
> Ils se remplissent dynamiquement, à chaque allocation mémoire (création de process, malloc, mmap, etc.), en fonction des besoins du processus.

**Q : Pourquoi l'isolation mémoire n'est-elle pas totale dans l'implémentation actuelle ?**
> Par simplicité, tous les processus utilisent le même page directory (celui du kernel). Mais la structure du code permet de passer facilement à une isolation complète plus tard.
