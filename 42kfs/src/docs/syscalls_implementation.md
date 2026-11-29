# System Calls Implementation

## Vue d'ensemble

Cette implémentation fournit l'infrastructure de base pour les appels système (syscalls) dans le kernel, bien que la gestion complète des processus ne soit pas encore disponible.

## Architecture

### Mécanisme

Les syscalls utilisent l'interruption logicielle **INT 0x80** (convention Linux i386) :
- L'IDT est configuré avec le flag `DPL=3` pour l'interruption 0x80, permettant aux processus en mode utilisateur de l'invoquer
- Les arguments sont passés via les registres selon la convention i386
- Le résultat est retourné dans le registre EAX

### Convention de passage d'arguments (Linux i386)

| Registre | Usage |
|----------|-------|
| EAX | Numéro du syscall |
| EBX | Argument 1 |
| ECX | Argument 2 |
| EDX | Argument 3 |
| ESI | Argument 4 (si nécessaire) |
| EDI | Argument 5 (si nécessaire) |
| **EAX** | **Valeur de retour** |

## Syscalls implémentés

### 1. SYS_EXIT (1)
```c
void syscall_exit(int32_t status);
```
- Termine le processus courant (actuellement, arrête le système)
- **Status** : Implémentation partielle (pas de gestion de processus)

### 2. SYS_READ (3)
```c
int32_t syscall_read(int32_t fd, void *buf, uint32_t count);
```
- Lit des données depuis un descripteur de fichier
- **Status** : Stub (retourne -1, à implémenter avec le système de fichiers)

### 3. SYS_WRITE (4)
```c
int32_t syscall_write(int32_t fd, const char *buf, uint32_t count);
```
- Écrit des données vers un descripteur de fichier
- **Status** : Implémenté pour stdout (1) et stderr (2)
- Retourne le nombre d'octets écrits, ou -1 en cas d'erreur

### 4. SYS_OPEN (5)
```c
int32_t syscall_open(const char *pathname, int32_t flags, uint32_t mode);
```
- Ouvre un fichier
- **Status** : Stub (retourne -1, à implémenter avec le système de fichiers)

### 5. SYS_CLOSE (6)
```c
int32_t syscall_close(int32_t fd);
```
- Ferme un descripteur de fichier
- **Status** : Stub (retourne -1, à implémenter avec le système de fichiers)

## Fichiers

### Headers
- `src/interrupt/syscall.h` : Interface publique des syscalls
- `src/test_tools/syscall_test.h` : Interface de test

### Sources
- `src/interrupt/syscall.c` : Implémentation des syscalls et dispatcher
- `src/test_tools/syscall_test.c` : Suite de tests pour les syscalls

## Utilisation

### Initialisation
```c
// Dans init_interrupt()
init_syscall();
```

### Appel direct (depuis le kernel)
```c
// Via les wrappers
int32_t result = syscall_write(1, "Hello\n", 6);
```

### Appel depuis le mode utilisateur (quand les processus seront implémentés)
```c
// Assembleur inline
__asm__ volatile(
    "int $0x80"
    : "=a"(result)
    : "a"(SYS_WRITE), "b"(fd), "c"(buf), "d"(count)
    : "memory"
);
```

### Tests
```c
#include "syscall_test.h"

// Exécuter la suite de tests
test_syscalls();
```

## Extension

### Ajouter un nouveau syscall

1. **Définir le numéro** dans `syscall.h` :
```c
#define SYS_CUSTOM 42
```

2. **Implémenter le handler** dans `syscall.c` :
```c
static int32_t sys_custom(interrupt_frame_t *frame)
{
    uint32_t arg1 = frame->ebx;
    uint32_t arg2 = frame->ecx;
    // ... implémentation ...
    return result;
}
```

3. **Enregistrer dans la table** :
```c
void init_syscall(void)
{
    // ...
    syscall_table[SYS_CUSTOM] = sys_custom;
    // ...
}
```

4. **Créer un wrapper** (optionnel) :
```c
int32_t syscall_custom(uint32_t arg1, uint32_t arg2)
{
    return do_syscall(SYS_CUSTOM, arg1, arg2, 0);
}
```

## Limitations actuelles

1. **Pas de gestion de processus** : Les syscalls sont testables depuis le kernel, mais leur utilisation réelle nécessite des processus en mode utilisateur
2. **Pas de système de fichiers** : Les syscalls read/open/close sont des stubs
3. **Validation limitée** : Pas de vérification des pointeurs utilisateur (nécessite la pagination)
4. **Pas de gestion des permissions** : Tous les syscalls sont accessibles

## Prochaines étapes

1. ✅ Infrastructure de base (fait)
2. ⏳ Implémentation de la gestion de processus
3. ⏳ Ajout de la pagination et validation des pointeurs utilisateur
4. ⏳ Implémentation du système de fichiers
5. ⏳ Ajout de syscalls avancés (fork, exec, etc.)

## Références

- [Linux System Call Table (i386)](https://chromium.googlesource.com/chromiumos/docs/+/master/constants/syscalls.md)
- [Intel® 64 and IA-32 Architectures Software Developer's Manual](https://www.intel.com/content/www/us/en/architecture-and-technology/64-ia-32-architectures-software-developer-vol-3a-part-1-manual.html)
- [OSDev Wiki - System Calls](https://wiki.osdev.org/System_Calls)
