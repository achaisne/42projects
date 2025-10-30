# Implémentation de l'allocateur mémoire à liste chaînée

Date: 30 octobre 2025

## Vue d'ensemble

Remplacement du **bump allocator** par un **allocateur à liste chaînée avec first-fit** pour `kmalloc`/`vmalloc`, conforme aux exigences du sujet KFS-3 et KFS-4.

---

## Motivations

### Problèmes du bump allocator précédent

1. ❌ **`kfree()` ne faisait rien** - Violation des exigences du sujet
2. ❌ **`ksize()` retournait toujours 0** - Non fonctionnel
3. ❌ **Fragmentation impossible à réduire** - Mémoire perdue à jamais
4. ❌ **Limite de 10 MB atteinte rapidement** - Pas de réutilisation

### Conformité avec le sujet

Le sujet demande explicitement :
> • You must implement functions to **allocate, free and get size** of a variable.

Le mot "free" implique une vraie libération, pas un no-op.

---

## Architecture de la solution

### Structure de données

```c
typedef struct MemBlock
{
    uint32_t magic;           // 0x4D454D42 ("MEMB") pour validation
    uint32_t size;            // Taille du bloc (sans header)
    bool is_free;             // true = libre, false = alloué
    struct MemBlock *next;    // Bloc suivant
    struct MemBlock *prev;    // Bloc précédent
} MemBlock;
```

### Stratégies implémentées

#### 1. **First-Fit Allocation**
```c
static MemBlock *find_free_block(MemBlock **head, uint32_t size, ...)
```
- Parcourt la liste chaînée
- Sélectionne le premier bloc libre assez grand
- Réutilise la mémoire libérée

#### 2. **Block Splitting**
```c
static void split_block(MemBlock *block, uint32_t size)
```
- Si le bloc est trop grand, le divise en deux
- Évite le gaspillage d'espace
- Crée un nouveau bloc libre avec l'espace restant

#### 3. **Free Block Merging (Coalescing)**
```c
static void merge_free_blocks(MemBlock *block)
```
- Fusionne les blocs libres adjacents
- Réduit la fragmentation
- Améliore les chances de satisfaire de grandes allocations

---

## API complète

### kmalloc (mémoire physiquement contiguë)

```c
void *kmalloc(uint32_t size)
```
- ✅ Alloue de la mémoire physiquement contiguë
- ✅ Aligne à 8 bytes
- ✅ Retourne NULL en cas d'échec
- ✅ Utilise first-fit avec réutilisation

```c
void kfree(void *ptr)
```
- ✅ **Vraie libération** (marque le bloc comme libre)
- ✅ Valide le magic number (détecte la corruption)
- ✅ Détecte les double-free
- ✅ Fusionne automatiquement avec les blocs adjacents

```c
uint32_t ksize(void *ptr)
```
- ✅ **Retourne la vraie taille** allouée
- ✅ Valide le pointeur avant de retourner
- ✅ Retourne 0 si pointeur invalide

### vmalloc (mémoire physiquement non-contiguë)

```c
void *vmalloc(uint32_t size)
```
- ✅ Alloue de la mémoire virtuellement contiguë
- ✅ Pages physiques dispersées en RAM
- ✅ Aligne à PAGE_SIZE (4096 bytes)
- ✅ Mappe automatiquement les pages physiques

```c
void vfree(void *ptr)
```
- ✅ **Vraie libération** (marque le bloc comme libre)
- ✅ Valide le magic number
- ✅ Détecte les double-free
- ✅ Note: pages physiques restent mappées (optimisation future possible)

```c
uint32_t vsize(void *ptr)
```
- ✅ **Retourne la vraie taille** allouée
- ✅ Valide le pointeur avant de retourner

---

## Protection et sécurité

### 1. Magic Number Validation
```c
#define BLOCK_MAGIC 0x4D454D42  // "MEMB"
```
Chaque bloc contient un magic number pour détecter :
- Pointeurs corrompus
- Buffer overflows
- Erreurs de casting

### 2. Double-Free Detection
```c
if (block->is_free) {
    kernel_panic("kfree: double free detected", false);
    return;
}
```

### 3. NULL-Safe Operations
```c
if (ptr == NULL) {
    return;  // kfree(NULL) est sûr
}
```

---

## Tests intégrés

### Suite de tests complète

Fichier : `src/test_tools/memory_allocator_test.c`

Commande shell : `test-alloc`

#### Tests implémentés :

1. **test_kmalloc_basic** - Allocation/libération basique
2. **test_kmalloc_multiple** - Allocations multiples
3. **test_kmalloc_reuse** - Réutilisation de la mémoire
4. **test_vmalloc_basic** - vmalloc/vfree basique
5. **test_edge_cases** - Cas limites (NULL, zero size)

---

## Performances et optimisations

### Complexité temporelle

| Opération | Complexité | Note |
|-----------|------------|------|
| kmalloc() | O(N) | First-fit, N = nombre de blocs |
| kfree() | O(N) | Merge avec blocs adjacents |
| ksize() | O(1) | Lecture directe du header |
| vmalloc() | O(N + P) | N blocs + P pages à mapper |

### Mémoire overhead

- **Header par bloc** : 20 bytes (MemBlock)
- **Alignment** : 8 bytes pour kmalloc, 4096 pour vmalloc
- **Fragmentation** : Réduite grâce au merging

---

## Conformité avec les standards

### Respect des instructions de codage C

✅ **Indentation** : 4 espaces  
✅ **Types C99** : `uint32_t`, `bool`, etc.  
✅ **Commentaires Doxygen** : Toutes les fonctions documentées  
✅ **Nommage** : snake_case pour fonctions/variables  
✅ **Magic numbers** : Définis comme constantes (`BLOCK_MAGIC`)  
✅ **Ordre des éléments** : Headers puis defines puis structs puis fonctions  

### Conformité OSDev

Basé sur les recommandations de https://wiki.osdev.org/Memory_Allocation :

✅ Liste chaînée avec descripteurs de zones libres  
✅ First-fit allocation strategy  
✅ Block splitting pour éviter le gaspillage  
✅ Coalescing pour réduire la fragmentation  

---

## Limitations connues et améliorations futures

### Limitations actuelles

1. **First-fit uniquement** - Pourrait être amélioré avec best-fit ou buddy allocator
2. **Pages vmalloc non unmappées** - Optimisation possible en unmappant les pages libres
3. **Pas de protection des métadonnées** - Pourrait utiliser des pages de garde
4. **Pas de statistiques** - Nombre de blocs, fragmentation, etc.

### Améliorations possibles

1. **Statistiques d'allocation**
   ```c
   void kmalloc_stats(uint32_t *total, uint32_t *used, uint32_t *free);
   ```

2. **Allocation avec flags**
   ```c
   void *kmalloc_flags(uint32_t size, uint32_t flags);
   // ALLOC_ZERO, ALLOC_DMA, ALLOC_ATOMIC, etc.
   ```

3. **Slab allocator** pour objets de taille fixe
   ```c
   struct kmem_cache *kmem_cache_create(const char *name, size_t size);
   void *kmem_cache_alloc(struct kmem_cache *cache);
   ```

4. **Buddy allocator** pour réduire fragmentation externe

---

## Comparaison Avant/Après

| Feature | Bump Allocator | Linked-List Allocator |
|---------|----------------|------------------------|
| kfree() works | ❌ No-op | ✅ Vraie libération |
| ksize() works | ❌ Retourne 0 | ✅ Retourne vraie taille |
| Fragmentation | ❌ Impossible à réduire | ✅ Merging automatique |
| Réutilisation | ❌ Jamais | ✅ First-fit |
| Sécurité | ⚠️ Basique | ✅ Magic + double-free |
| Overhead | ✅ Minimal | ⚠️ 20 bytes/bloc |
| Complexité | O(1) | O(N) |

---

## Conclusion

✅ **Implémentation complète et fonctionnelle**  
✅ **Conforme aux exigences du sujet KFS-3/KFS-4**  
✅ **Basée sur les recommandations OSDev**  
✅ **Testable via la commande `test-alloc`**  
✅ **Respecte les instructions de codage du projet**  

Le kernel dispose maintenant d'un système de gestion mémoire **complet**, **stable** et **fonctionnel** comme demandé par le sujet.
