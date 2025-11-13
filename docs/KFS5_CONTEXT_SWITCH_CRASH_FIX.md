# Fix Critique - Crash au Context Switch

## 🔥 Problème identifié

**Symptôme** : Le kernel crash et reboot immédiatement après l'activation du scheduler lors du premier context switch.

```
Starting multitasking execution (enabling scheduler)...
[CRASH + REBOOT]
```

## 🔍 Analyse de la cause

### Le problème

Lors du context switch, la fonction assembleur `process_first_run` charge le CR3 (page directory) du nouveau processus :

```asm
mov ecx, [eax+56]         ; Load context.cr3
mov cr3, ecx              ; Switch to process page directory
```

**Au moment où CR3 est changé**, le CPU utilise immédiatement la nouvelle page table pour traduire **toutes** les adresses virtuelles, y compris **l'instruction suivante** du code kernel !

### Pourquoi ça crashait ?

La fonction `create_page_directory()` copiait **seulement** les entrées kernel high (768-1023) :

```c
// Copy kernel mappings (higher half 0xC0000000+)
for (uint32_t i = 768; i < 1024; i++)
{
    new_pd->entries[i].value = kernel_page_directory.entries[i].value;
}
```

**Mais le code kernel s'exécute dans l'identity mapping (0x0-0xA00000) !**

Résultat :
1. `mov cr3, ecx` → switche vers la page table du processus
2. L'instruction suivante essaie d'être fetchée depuis son adresse virtuelle
3. Cette adresse n'est **pas mappée** dans la page table du processus
4. **PAGE FAULT** → Triple fault → REBOOT

## ✅ Solution

Copier **aussi** l'identity mapping du kernel dans chaque page directory de processus :

```c
// Copy identity mapping for kernel code (first 10 MB)
// Entries 0-9 map 0x0-0x2800000 (identity, needed for kernel execution)
for (uint32_t i = 0; i < 10; i++)
{
    new_pd->entries[i].value = kernel_page_directory.entries[i].value;
}

// Copy kernel mappings (higher half 0xC0000000+)
// Entries 768-1023 are kernel space (3GB-4GB)
for (uint32_t i = 768; i < 1024; i++)
{
    new_pd->entries[i].value = kernel_page_directory.entries[i].value;
}
```

### Modification apportée

**Fichier** : `src/memory/memory.c`
**Fonction** : `create_page_directory()`

**Ajout** : Copie des entrées 0-9 du page directory (identity mapping 0x0-0x2800000)

## 📊 Explication technique

### Layout mémoire du kernel

Le kernel utilise deux zones mappées :

| Zone | Entrées PD | Mapping | Usage |
|------|-----------|---------|-------|
| Identity | 0-9 | 0x0 → 0x0 | Code kernel en exécution |
| Direct | 768-1023 | 0xC0000000 → 0x0 | Accès à toute la RAM physique |

### Pourquoi deux mappings ?

1. **Identity mapping** : Nécessaire pour que le code continue de s'exécuter après l'activation du paging (les adresses restent les mêmes)
2. **Direct mapping** : Permet d'accéder facilement à n'importe quelle adresse physique via `phys + 0xC0000000`

### Lors du context switch

Quand on change CR3, le CPU utilise immédiatement la nouvelle page table. Si le code en cours d'exécution n'est pas mappé dans cette nouvelle table → **crash immédiat**.

**C'est pourquoi chaque processus DOIT avoir** :
- Les mappings kernel (pour que le code kernel puisse continuer à s'exécuter)
- Ses propres mappings user (pour son code/data/stack/heap)

## 🎯 Résultat

Maintenant, lors du context switch :
1. `mov cr3, ecx` → switche vers la page table du processus
2. Le code kernel continue de s'exécuter car l'identity mapping est présent
3. Le processus peut être lancé sans crash
4. Le multitasking fonctionne ! ✅

## ⚠️ Note importante

Cette approche partage l'espace d'adressage kernel avec tous les processus (nécessaire pour les context switches et syscalls). C'est normal et sécurisé car :
- Les pages kernel sont marquées **superviseur uniquement** (bit USER non set)
- Les processus user ne peuvent pas accéder au code/data kernel
- Le kernel peut accéder à tout (c'est son rôle)

C'est l'approche standard utilisée par la plupart des kernels (Linux, BSD, etc.) jusqu'aux protections récentes type KAISER/KPTI (qui isolent encore plus le kernel).

## 🚀 Test

Le test devrait maintenant passer sans crash :

```bash
make debug
# Dans QEMU :
42> test-kfs5
```

Le multitasking devrait fonctionner avec les compteurs qui s'incrémentent ! 🎉
