# Revue de l'implémentation de la mémoire - Kernel i386

Date: 29 octobre 2025

## ✅ Points conformes

### 1. Structure du code
- ✅ Header protégé par `#pragma once`
- ✅ Ordre des éléments respecté (includes → defines → types → fonctions)
- ✅ Types C99 utilisés (`uint32_t`, `uint8_t`, etc.)
- ✅ Indentation à 4 espaces
- ✅ Commentaires Doxygen présents

### 2. Flags de compilation
- ✅ `-fno-builtin`
- ✅ `-fno-stack-protector`
- ✅ `-nostdlib`
- ✅ `-ffreestanding`
- ✅ `-Wall -Wextra -Werror`

### 3. Pagination
- ✅ Structures de page directory et page table définies
- ✅ Fonction `map_page()` implémentée
- ✅ Fonction `unmap_page()` implémentée
- ✅ Activation de la pagination dans `memory_init()`

### 4. Gestion de la mémoire physique
- ✅ Bitmap pour la gestion des pages physiques
- ✅ `alloc_phys_page()` implémenté
- ✅ `free_phys_page()` implémenté

### 5. Espaces mémoire
- ✅ `KERNEL_SPACE_START` défini (0xC0000000)
- ✅ `USER_SPACE_END` défini (0xBFFFFFFF)
- ✅ Séparation kernel/user space

### 6. API mémoire
- ✅ `kmalloc()` implémenté
- ✅ `kfree()` implémenté
- ✅ `ksize()` implémenté
- ✅ `kbrk()` implémenté
- ✅ `vmalloc()` implémenté
- ✅ `vfree()` implémenté
- ✅ `vsize()` implémenté
- ✅ `vbrk()` implémenté

### 7. Kernel panic
- ✅ Fonction `kernel_panic()` implémentée
- ✅ Différenciation panic fatal/non-fatal

### 8. Taille
- ✅ Limite de 10 MB respectée (`MAX_PHYS_MEM`)

---

## ❌ Problèmes critiques

### 1. 🔴 **memory_init() n'est PAS appelée !**
**Impact**: La pagination n'est jamais activée, le kernel tourne en mode non-paginé !

**Fichier**: `src/kernel.c`

**Solution**:
```c
void kernel_main()
{
    memory_init();          // ← AJOUTER CECI EN PREMIER !
    init_interupt();
    timer_init(10);
    keyboard_init();
    tty_init();
    tty_switch(0);
    tty_refresh();
    shell_run();
}
```

---

### 2. 🟡 **Bump allocator sans vraie libération**
**Impact**: Les fonctions `kfree()` et `vfree()` ne font rien.

**Contexte**: Un "bump allocator" ne peut pas libérer de mémoire individuellement. C'est acceptable pour un kernel minimaliste, mais documentez cette limitation.

**Recommandation**: Ajouter un commentaire dans le header pour prévenir l'utilisateur :
```c
/**
 * @brief Free memory allocated by kmalloc (NO-OP in bump allocator)
 * @note The current implementation uses a bump allocator which does not support
 *       individual memory deallocation. This function is provided for API
 *       completeness but does nothing.
 * @param ptr Pointer to free (ignored)
 */
void kfree(void *ptr);
```

---

### 3. 🟡 **ksize() et vsize() retournent toujours 0**
**Impact**: Impossible de connaître la taille d'une allocation.

**Solution possible**:
- Stocker la taille avant chaque allocation (header)
- Ou documenter que ces fonctions ne sont pas supportées

---

### 4. 🟠 **Gestion des flags PAGE_USER**
**Impact**: Le code ne vérifie jamais qui accède à la mémoire (pas de protection user/kernel effective).

**Note du sujet**: "Careful, you don't have the tools yet to know who's accessing the memory, so all of this is theoric at the moment"

**Status**: ✅ Acceptable pour l'instant, mais à implémenter plus tard avec les ring levels.

---

### 5. 🟠 **memory_init() map en dur 1 MB**
**Code actuel**:
```c
for (uint32_t addr = KERNEL_SPACE_START; addr < KERNEL_SPACE_START + (1 << 20); addr += PAGE_SIZE)
{
    uint32_t phys = addr - KERNEL_SPACE_START + 0x100000;
    map_page(addr, phys, PAGE_RW);
}
```

**Problème**: Les flags ne contiennent pas `PAGE_PRESENT` explicitement (mais `map_page()` l'ajoute).

**Recommandation**: Utiliser `PAGE_PRESENT | PAGE_RW` pour plus de clarté.

---

### 6. 🟠 **Pas de vérification de sécurité dans map_page()**
**Risque**: Un appel `map_page()` peut écraser des mappings critiques sans vérification.

**Recommandation**: Ajouter des assertions ou kernel_panic si :
- On essaie de mapper au-dessus de `kernel_heap_end`
- On essaie de mapper une page déjà mappée
- Les flags sont invalides

---

### 7. 🟡 **Initialisation du bitmap physique**
**Code actuel**:
```c
for (uint32_t i = 0; i < sizeof(phys_bitmap); ++i)
{
    phys_bitmap[i] = 0;
}
```

**Problème**: Ce code initialise le bitmap à 0, mais il faudrait réserver les pages déjà utilisées :
- Pages 0-1 MB (BIOS, VGA, etc.)
- Pages du kernel
- Pages des tables de pages

**Solution**:
```c
// Reserve first 256 pages (1 MB for BIOS, VGA, kernel code)
for (uint32_t i = 0; i < 256; ++i)
{
    uint32_t byte = i / 8;
    uint8_t bit = 1 << (i % 8);
    phys_bitmap[byte] |= bit;
}
```

---

### 8. 🔴 **Conversion d'adresse virtuelle → physique dans map_page()**
**Code problématique**:
```c
pt = (PageTable *)(pd->entries[pd_idx].value & 0xFFFFF000);
```

**Problème**: `pd->entries[pd_idx].value` contient une **adresse physique**, mais vous l'utilisez comme pointeur (adresse virtuelle) !

**Impact**: Cela causera un crash dès que la pagination est activée et que vous essayez de créer une nouvelle table de pages.

**Solution**: Utiliser l'identity mapping ou mapper les tables de pages dans l'espace kernel.

---

## 🔧 Problèmes de style

### 1. Ordre des includes dans memory.c
**Actuel**:
```c
// Bump allocator for kernel
#include <stdint.h>
#include "memory/memory.h"
#include "kernel.h"
#include "libc.h"
```

**Devrait être** (selon les règles):
```c
#include "memory/memory.h"
#include <stdint.h>
#include "kernel.h"
#include "libc.h"
```
(Header propre en premier)

### 2. Commentaire en français
```c
// Bump allocator for kernel
```
Devrait être en anglais selon les règles (c'est déjà le cas ✅).

---

## 📋 Checklist du sujet

| Requirement | Status | Notes |
|-------------|--------|-------|
| ✅ Enable memory paging | ⚠️ PARTIAL | Code présent mais `memory_init()` non appelée |
| ✅ Memory structure with paging | ✅ OK | PageDirectory, PageTable présents |
| ✅ Memory rights handling | ⚠️ PARTIAL | Flags définis mais pas encore exploités |
| ✅ Kernel and User space defined | ✅ OK | `KERNEL_SPACE_START`, `USER_SPACE_END` |
| ✅ Page allocation functions | ✅ OK | `alloc_phys_page()`, `free_phys_page()` |
| ✅ kmalloc, kfree, ksize, kbrk | ⚠️ PARTIAL | Présents mais kfree/ksize non fonctionnels |
| ✅ vmalloc, vfree, vsize, vbrk | ⚠️ PARTIAL | Présents mais vfree/vsize non fonctionnels |
| ✅ Kernel panic handling | ✅ OK | Implémenté avec distinction fatal/non-fatal |
| ✅ Work < 10 MB | ✅ OK | Limité à 10 MB |

---

## 🎯 Actions prioritaires

### Priorité 1 - CRITIQUE
1. **Appeler `memory_init()` dans `kernel_main()`**
2. **Corriger le bug de conversion virtuel/physique dans `map_page()`**
3. **Initialiser correctement le bitmap physique**

### Priorité 2 - IMPORTANT
4. Documenter les limitations du bump allocator
5. Ajouter des vérifications de sécurité dans `map_page()`
6. Implémenter un vrai système de gestion de taille pour `ksize()`/`vsize()`

### Priorité 3 - AMÉLIORATION
7. Corriger l'ordre des includes
8. Ajouter des tests de robustesse
9. Documenter la stratégie de mapping virtuel/physique

---

## 📚 Documentation recommandée

Créer un document `docs/memory_strategy.md` qui explique :
- La stratégie de mapping (identity mapping, higher-half, etc.)
- Les limitations du bump allocator
- Le plan pour implémenter un vrai allocateur (free-list, buddy system, slab, etc.)
- La gestion future des droits user/kernel

---

## ✅ Conclusion

Votre implémentation est **bien structurée** et suit la plupart des bonnes pratiques. Les points critiques à corriger sont :

1. 🔴 **Appeler `memory_init()`** (le plus critique !)
2. 🔴 **Corriger le bug de mapping des tables de pages**
3. 🟡 **Initialiser correctement le bitmap physique**

Une fois ces corrections faites, votre système mémoire sera **fonctionnel** pour un kernel minimaliste i386. Les limitations du bump allocator sont acceptables dans un premier temps.
