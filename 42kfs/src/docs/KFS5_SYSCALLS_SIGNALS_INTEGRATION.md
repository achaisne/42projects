# Améliorations KFS-5 : Intégration Syscalls, Signaux et Exceptions

## Date : 11 novembre 2025

Ce document récapitule les améliorations apportées au kernel suite à l'implémentation des processus (KFS-5).

## 1. Syscalls Étendus

### Syscalls Implémentés

Tous les syscalls suivants ont été connectés aux helpers de processus et sont maintenant fonctionnels :

| Syscall | Numéro | Description | Status |
|---------|--------|-------------|--------|
| `fork` | 2 | Crée un processus enfant (copie du parent) | ✅ Implémenté |
| `wait` | 7 | Attend la terminaison d'un processus enfant | ✅ Implémenté |
| `getpid` | 20 | Obtient l'ID du processus courant | ✅ Implémenté |
| `getuid` | 24 | Obtient l'ID utilisateur du processus | ✅ Implémenté |
| `kill` | 37 | Envoie un signal à un processus | ✅ Implémenté |
| `brk` | 45 | Modifie la taille du segment de données | ✅ Implémenté |
| `signal` | 48 | Enregistre un handler de signal | ✅ Implémenté |
| `getppid` | 64 | Obtient l'ID du processus parent | ✅ Implémenté |
| `mmap` | 90 | Alloue de la mémoire virtuelle | ✅ Implémenté |
| `munmap` | 91 | Libère de la mémoire virtuelle | ✅ Implémenté |
| `sbrk` | 213 | Augmente l'espace de données du programme | ✅ Implémenté |

### Fichiers Modifiés

- **`src/interrupt/syscall.h`** : Ajout des définitions de syscalls
- **`src/interrupt/syscall.c`** : Implémentation des handlers de syscalls
  - Connexion avec les helpers dans `syscall_helpers.c`
  - Tous les syscalls utilisent désormais la table des syscalls

### Utilisation

Les syscalls peuvent être appelés depuis le code utilisateur via `int 0x80` :

```c
// Exemple : getpid
uint32_t pid;
__asm__ volatile(
    "mov $20, %%eax\n"     // SYS_GETPID
    "int $0x80\n"
    "mov %%eax, %0"
    : "=r"(pid)
    :
    : "eax"
);
```

## 2. Intégration Exceptions → Signaux

### Principe

Les exceptions CPU sont maintenant converties en signaux POSIX envoyés aux processus, permettant une gestion élégante des erreurs au niveau processus.

### Mapping Exceptions → Signaux

| Exception | Signal | Description |
|-----------|--------|-------------|
| Divide by Zero (#0) | `SIGFPE` | Erreur arithmétique |
| Breakpoint (#3) | `SIGTRAP` | Point d'arrêt |
| Invalid Opcode (#6) | `SIGILL` | Instruction illégale |
| General Protection Fault (#13) | `SIGSEGV` | Violation de protection |
| Page Fault (#14) | `SIGSEGV` | Faute de page |

### Comportement

1. **En contexte processus** :
   - L'exception génère un signal
   - Le signal est mis en queue dans le processus
   - Le handler de signal du processus est appelé (si enregistré)
   - Si aucun handler : le processus est terminé

2. **En contexte kernel** :
   - L'exception provoque un kernel panic (comportement inchangé)

### Fichiers Modifiés

- **`src/interrupt/exceptions.c`** :
  - Ajout de `send_signal_or_panic()` pour distinguer contexte kernel/processus
  - Modification des handlers d'exceptions critiques
  - Les exceptions envoient maintenant des signaux au processus courant

### Exemple

```c
// Enregistrer un handler pour SIGSEGV
void segfault_handler(uint32_t signal, interrupt_frame_t *frame) {
    printk("Caught segmentation fault!\n");
    // Gérer l'erreur...
}

process_set_signal_handler(current_process, SIGSEGV, segfault_handler);

// Si un segfault se produit, le handler sera appelé au lieu de tuer le processus
```

## 3. Livraison des Signaux

### Mécanisme

Les signaux en attente sont livrés automatiquement par le scheduler à chaque tick du timer :

1. Timer tick (IRQ0)
2. `scheduler_tick()` appelé
3. `process_deliver_signals()` livre tous les signaux en attente
4. Les handlers de signaux sont exécutés

### Signaux Non-Catchables

Les signaux `SIGKILL` (9) et `SIGSTOP` (20) ne peuvent pas être interceptés (conformité POSIX).

## 4. Tests Ajoutés

### Test Suite : Syscalls Étendus

**Fichier** : `src/test_tools/syscalls/test_syscalls_extended.c`

**Tests** :
- ✅ `test_getpid_syscall` : Vérifie que getpid retourne le bon PID
- ✅ `test_getuid_syscall` : Vérifie que getuid retourne le bon UID
- ✅ `test_getppid_syscall` : Vérifie que getppid retourne le PID parent
- ✅ `test_signal_syscall` : Enregistre un handler de signal
- ✅ `test_kill_syscall` : Envoie un signal et vérifie la réception
- ✅ `test_sbrk_syscall` : Alloue de la mémoire avec sbrk

**Commande shell** : `test-syscalls-ext`

### Test Suite : Exception → Signal

**Fichier** : `src/test_tools/interrupts/test_exception_signals.c`

**Tests** :
- ✅ Enregistrement des handlers pour `SIGFPE`, `SIGILL`, `SIGSEGV`, `SIGTRAP`
- ✅ Vérification que `SIGKILL` et `SIGSTOP` ne peuvent pas être interceptés

**Commande shell** : `test-exc-signals`

## 5. Commandes Shell Ajoutées

```
test-syscalls-ext  - Test extended syscalls (fork, wait, signal, kill, etc.)
test-exc-signals   - Test exception to signal integration
```

## 6. Architecture Globale

```
┌─────────────────────────────────────────────────────────────┐
│                        User Space                           │
│  ┌──────────────┐        ┌──────────────┐                  │
│  │  Process A   │        │  Process B   │                  │
│  │  - Signal    │        │  - Signal    │                  │
│  │    handlers  │        │    handlers  │                  │
│  └──────────────┘        └──────────────┘                  │
│         │ syscall             │ syscall                     │
└─────────┼─────────────────────┼─────────────────────────────┘
          │ int 0x80            │ int 0x80
          ▼                     ▼
┌─────────────────────────────────────────────────────────────┐
│                      Kernel Space                           │
│  ┌────────────────────────────────────────────────────┐    │
│  │              Syscall Handler (INT 0x80)            │    │
│  │  fork │ wait │ getpid │ signal │ kill │ sbrk ...  │    │
│  └─────────────────────┬──────────────────────────────┘    │
│                        │                                     │
│  ┌─────────────────────▼──────────────────────────────┐    │
│  │          Process Management Layer                   │    │
│  │  - process_fork()                                   │    │
│  │  - process_wait()                                   │    │
│  │  - process_queue_signal()                           │    │
│  │  - process_deliver_signals()  ◄─── Scheduler       │    │
│  └────────────────────────────────────────────────────┘    │
│                        ▲                                     │
│  ┌─────────────────────┴──────────────────────────────┐    │
│  │         Exception Handlers                          │    │
│  │  #0 Divide by Zero    → SIGFPE                      │    │
│  │  #3 Breakpoint        → SIGTRAP                     │    │
│  │  #6 Invalid Opcode    → SIGILL                      │    │
│  │  #13 GPF             → SIGSEGV                      │    │
│  │  #14 Page Fault      → SIGSEGV                      │    │
│  └────────────────────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────┘
```

## 7. Conformité KFS-5

### Exigences Satisfaites

- ✅ **V.1 Data** : Structures de processus complètes avec signaux
- ✅ **Helpers syscalls** : fork, wait, exit, getuid, signal, kill implémentés
- ✅ **V.2 Memory** : Gestion de la mémoire par processus avec pagination
- ✅ **V.3 Execution** : Multitasking avec scheduler
- ✅ **V.4 Testing** : Tests fonctionnels via shell
- ✅ **V.5 Other** : mmap/munmap pour gestion mémoire virtuelle

### Améliorations au-delà des Exigences

- ✅ Intégration complète exceptions → signaux
- ✅ Livraison automatique des signaux par le scheduler
- ✅ Distinction contexte kernel/processus pour les exceptions
- ✅ Suite de tests complète pour validation

## 8. Prochaines Étapes Possibles

1. **File System** : Implémenter un système de fichiers pour rendre `open`, `read`, `close` fonctionnels
2. **Exec** : Implémenter `execve` pour charger des binaires
3. **Pipes** : Communication inter-processus via pipes
4. **Scheduler avancé** : Priorités, time slicing configurable
5. **Copy-on-Write** : Optimisation du fork avec COW

## 9. Compilation et Tests

```bash
# Compilation
make clean
make

# Lancement
make run

# Tests dans le shell
test-syscalls-ext    # Tests des nouveaux syscalls
test-exc-signals     # Tests exception → signal
test-processes       # Tests de processus complets
test-all            # Tous les tests
```

## 10. Résumé Technique

| Composant | Fichiers Modifiés | Lignes Ajoutées | Status |
|-----------|-------------------|-----------------|--------|
| Syscalls | 2 fichiers | ~200 lignes | ✅ Complet |
| Exceptions | 1 fichier | ~50 lignes | ✅ Complet |
| Tests | 4 fichiers | ~400 lignes | ✅ Complet |
| Shell | 1 fichier | ~10 lignes | ✅ Complet |

---

**Auteur** : GitHub Copilot (Agent Autonome)  
**Date** : 11 novembre 2025  
**Branch** : kfs-5-processes
