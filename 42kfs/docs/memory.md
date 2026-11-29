# Cartographie de l’espace virtuel (4 Go)

Voici la cartographie synthétique de l’espace d’adressage virtuel i386 dans ce kernel :

```
0x00000000 ──────────────────────────────────────────────┐
|                                                       |
|   [User space]                                        |
|   (processus utilisateurs, heap, stack, mmap, etc.)    |
|   ~3 Go disponibles                                   |
|                                                       |
0xBFFFFFFF ──────────────────────────────────────────────┘
0xC0000000 ──────────────┬───────────────────────────────┐
|   [Kernel space]       |                               |
|                        |                               |
| 0xC0000000             | Début du kernel (higher-half) |
| 0xC0000000 - 0xC0100000| Code, données, bss, structures|
|                        |  + stack kernel principale    |
| 0xC0100000             | Début du heap kernel (kmalloc)|
| 0xC0100000 - 0xC0A00000| Heap kernel (10 Mo, DMA-friendly)|
| 0xC0A00000             | Début de la zone vmalloc      |
| 0xC0A00000 - 0xC0C00000| vmalloc (2 Mo, non DMA)       |
| 0xC0C00000             | (non utilisé, réservé)        |
| ...                    | ...                           |
| 0xFFFFFFFF             | Fin de l’espace virtuel       |
└────────────────────────┴───────────────────────────────┘
```

**Remarques** :
- L’espace utilisateur (~3 Go) est séparé de l’espace noyau (1 Go) pour la sécurité.
- Les adresses et tailles sont fixées par les macros (`KERNEL_SPACE_START`, `VMALLOC_START`, etc.).
- La stack kernel principale est incluse dans la zone initiale du noyau, avant le heap, et sa position exacte dépend du linker script (`linker.ld`).

## Stack kernel



## Heap kernel et vmalloc

- **Heap principal** (`kmalloc`) : de `0xC0100000` à `0xC0A00000` (10 Mo), physiquement contigu (DMA-friendly).
- **Zone vmalloc** : de `0xC0A00000` à `0xC0C00000` (2 Mo), virtuellement contigu, physiquement dispersé (non DMA-friendly).

### Kernel Heap and Vmalloc

#### Séparation et continuité des espaces

Le heap noyau (kernel heap) commence à `KERNEL_SPACE_START` (ex: 0xC0000000) et s'étend jusqu'à `VMALLOC_START` (ex: 0xC0A00000). La zone vmalloc commence exactement à `VMALLOC_START` et finit à `VMALLOC_END` (ex: 0xC0C00000). Il n'y a pas de trou : la fin du heap est le début de vmalloc.

**Résumé des plages :**

- Heap noyau : `[KERNEL_SPACE_START, VMALLOC_START[`  (allocations kmalloc/kfree)
- Vmalloc : `[VMALLOC_START, VMALLOC_END[`  (allocations vmalloc/vfree)

#### Rôle de kbrk

`kbrk` permet d'avancer la limite haute (break) du heap noyau, c'est-à-dire de réserver un nouveau bloc de mémoire brute dans la zone `[KERNEL_SPACE_START, VMALLOC_START[`. Elle ne fait pas d'allocation fine : elle sert à l'allocateur dynamique (kmalloc) pour obtenir plus d'espace si besoin. Elle ne mappe pas de nouvelles pages : tout le heap noyau est déjà mappé au boot.

#### Rôle de vbrk

`vbrk` fonctionne de façon similaire pour la zone vmalloc, mais chaque page virtuelle nouvellement allouée est mappée dynamiquement à une page physique libre (mapping à la volée).

#### Mapping virtuel/physique

- **Heap noyau** : le mapping virtuel/physique est statique, fait au démarrage par `memory_init` (toute la plage du heap est mappée d'un coup).
- **Vmalloc** : le mapping est dynamique : chaque nouvelle page virtuelle allouée via `vmalloc` ou `vbrk` est reliée à une page physique libre via `map_page`.

**Schéma simplifié :**


```text
0xC0000000 [KERNEL_SPACE_START]
	|-- Heap noyau (kmalloc/kfree) --| 0xC0A00000 [VMALLOC_START]
	|-- Vmalloc (vmalloc/vfree) ----| 0xC0C00000 [VMALLOC_END]
```

Cette organisation garantit que le heap et la zone vmalloc sont contigus en virtuel, mais servent à des usages différents : le heap pour les allocations classiques, vmalloc pour les allocations paginées/non contiguës physiquement.

## “DMA-friendly” : définition

- “DMA-friendly” signifie que la mémoire allouée est physiquement contiguë, donc utilisable directement par un contrôleur DMA (Direct Memory Access) pour des transferts rapides RAM ↔ périphériques.
- Seules les allocations via `kmalloc` sont DMA-friendly.
- Les allocations via `vmalloc` sont virtuellement contiguës mais physiquement dispersées : elles ne conviennent pas au DMA.

## Rôle du linker script pour la stack

- Le linker script (`linker.ld`) place le binaire du noyau à partir de 1 Mo en RAM physique.
- Il définit les sections `.text`, `.data`, `.bss`, etc., mais ne réserve pas explicitement une section `.stack`.
- La stack kernel principale est donc incluse dans la zone initiale, avant le heap, et sa taille dépend de la configuration du compilateur/bootloader.

---

# Memory Management in ft_kfs

## Placement du tas noyau (`kernel_heap_start`)

Le tas du noyau (utilisé par `kmalloc`) commence à l'adresse virtuelle :

```c
static uint32_t kernel_heap_start = KERNEL_SPACE_START + (1 << 20); // Après le mapping initial
```

### Explication

- `KERNEL_SPACE_START` est la base de l'espace virtuel du noyau (typiquement `0xC0000000` sur i386, higher-half kernel).
- `(1 << 20)` correspond à 1 Mo (2^20 = 1 048 576).
- Le tas commence donc à `KERNEL_SPACE_START + 1 Mo`, soit juste après la zone réservée au binaire du noyau.

### Qu'est-ce que la « zone initiale réservée » ?

Cette zone correspond à :

- Le code du noyau (.text)
- Les données statiques (.data, .rodata)
- La pile du noyau
- Les structures statiques (page directory, page tables, bitmap, etc.)
- La section BSS (données non initialisées)

Au chargement, le binaire du noyau est placé en mémoire physique basse (typiquement à partir de 0x00100000 = 1 Mo).

### Mapping virtuel/physique

Au démarrage, le noyau met en place deux mappings :

- **Identity mapping** : les 10 Mo de mémoire physique (0x0 à 0xA00000) sont accessibles à la même adresse virtuelle (utile pour le boot et les accès directs).
- **Higher-half mapping** : la même zone physique (0x0 à 0xA00000) est aussi mappée à partir de `KERNEL_SPACE_START` (0xC0000000) dans l'espace virtuel du noyau.

Cela permet au noyau d'accéder à son code, ses données et ses structures via des adresses virtuelles élevées, tout en gardant la compatibilité avec les accès physiques directs.

### Pourquoi le tas commence-t-il juste après ?

Pour garantir qu'aucune allocation dynamique ne viendra écraser le code, les données statiques ou les structures critiques du noyau, le tas (`kernel_heap_start`) commence juste après la zone mappée pour le noyau.

### Schéma synthétique (exemple)

| Adresse virtuelle         | Contenu                                 |
|--------------------------|-----------------------------------------|
| 0xC0000000               | Début du mapping higher-half            |
| 0xC0000000 - 0xC0100000  | Code, données, bss, structures noyau    |
| 0xC0100000               | Début du tas noyau (`kernel_heap_start`)|
| ...                      | Tas dynamique (kmalloc)                 |
| 0xC0A00000               | Fin du mapping initial (10 Mo)          |

Le tas est limité à 10 Mo dans cette implémentation, mais ce schéma peut évoluer selon les besoins.

### Résumé

Le tas du noyau commence juste après la zone réservée au binaire et aux structures statiques, dans l'espace virtuel du noyau, pour garantir la sécurité et l'isolation des allocations dynamiques.

# Gestion de la mémoire dans ft_kfs

Cette documentation décrit le fonctionnement de la gestion mémoire dans le kernel ft_kfs (i386), en s'appuyant sur l'implémentation du fichier [`src/memory/memory.c`](../src/memory/memory.c).


## 1. Types de mémoire gérés

- **Mémoire physique** : suivie via un bitmap (`phys_bitmap`), chaque bit représentant une page physique (libre/occupée).
- **Mémoire virtuelle** : gérée par pagination (paging), avec mapping identité (boot) et higher-half (kernel).
- **Heap kernel (kmalloc/kfree)** : allocation dynamique pour le noyau, via une liste chaînée de blocs.
- **Heap vmalloc/vfree** : allocation virtuelle page-alignée, potentiellement non contiguë physiquement.


## 2. Initialisation

La fonction [`memory_init()`](../src/memory/memory.c) :

- Initialise le répertoire de pages et les tables de pages pré-allouées (16 tables pour 64 Mo max).
- Initialise le bitmap physique à 0 (tout libre).
- Réserve les pages physiques utilisées par le noyau et le heap kernel.
- Mappe en identité les 10 Mo de base (0x0 → 0x0) pour le boot.
- Mappe le kernel en higher-half (0xC0000000 → 0x0).
- Active la pagination (CR0, CR3).


## 3. Gestion de la mémoire physique

- **Bitmap** : chaque bit représente une page physique (0 = libre, 1 = occupée).
- [`alloc_phys_page()`](../src/memory/memory.c) : cherche le premier bit à 0, le met à 1, retourne l’adresse physique correspondante.
- [`free_phys_page(addr)`](../src/memory/memory.c) : remet à 0 le bit correspondant à la page physique.


### Où est stocké phys_bitmap en RAM ?

Le tableau `phys_bitmap` est une variable statique globale :

```c
static uint8_t phys_bitmap[PHYS_PAGES / 8] = {0};
```

- Il est stocké dans la section .bss ou .data du noyau, donc dans la mémoire physique réservée au kernel (dans les premières pages physiques, typiquement à partir de 0x0).
- Son adresse exacte dépend du linker, mais il est toujours accessible dès le boot.
- Pour connaître son adresse à l’exécution, tu peux ajouter dans le code kernel :

```c
printk("phys_bitmap @ %p\n", phys_bitmap);
```

Cela affichera son adresse virtuelle (qui, au boot, correspond à une adresse physique via le mapping identité).


### Limite MAX_PHYS_MEM et nombre de tables de pages

La macro `MAX_PHYS_MEM` définit la quantité maximale de mémoire physique gérée par le noyau :

```c
#define MAX_PHYS_MEM (64 * 1024 * 1024) // 64 MB max
```

- Cela signifie que le noyau ne gère que les 64 Mo de RAM les plus bas (même si la machine en a plus).
- Cette limite est directement liée au nombre de tables de pages préallouées (`MAX_PAGE_TABLES = 16`).
- Chaque table de pages permet de mapper 4 Mo d’espace mémoire virtuelle : 16 × 4 Mo = 64 Mo.
- Le bitmap physique (`phys_bitmap`) ne gère donc que 64 Mo de pages physiques.

**Pourquoi cette limite ?**

- Pour simplifier la gestion mémoire et éviter d’avoir à allouer dynamiquement des tables de pages.
- Cela suffit pour un kernel minimaliste ou pédagogique.

**Conséquence :**

- Toute tentative de mapper ou d’allouer au-delà de 64 Mo échouera (plus de tables de pages, bitmap trop petit).



## 4. Pagination (Paging)

### Opérations assembleur nécessaires pour la pagination x86

Pour activer et maintenir la pagination sur x86, le noyau doit effectuer quelques opérations assembleur :

- **Charger l’adresse du page directory dans CR3** :
```c
asm volatile("mov %0, %%cr3" : : "r"(&kernel_page_directory));
```
- **Activer le bit PG (paging) dans CR0** :
```c
uint32_t cr0;
asm volatile("mov %%cr0, %0" : "=r"(cr0));
cr0 |= 0x80000001;
asm volatile("mov %0, %%cr0" : : "r"(cr0));
```
- **Invalider une entrée du TLB après modification d’un mapping** :
```c
asm volatile("invlpg (%0)" : : "r"(virt_addr) : "memory");
```

#### À quoi sert `invlpg` ?

Le TLB (Translation Lookaside Buffer) est un cache interne du CPU qui mémorise les traductions virtuel→physique. Quand le noyau modifie un mapping (ajout, suppression, changement de droits), il doit invalider l’entrée du TLB correspondante pour forcer le CPU à relire les tables de pages : c’est le rôle de l’instruction `invlpg`. Sans cela, le CPU pourrait continuer à utiliser une ancienne traduction obsolète, causant des bugs subtils.

**Résumé** : tout le reste de la gestion mémoire (création/remplissage des tables, mapping/démapping) se fait en C ; seules ces instructions assembleur sont indispensables pour la pagination sur x86.

- **Tables de pages** : 16 tables de pages pré-allouées (4 Mo chacune).
- **Mapping** :
	- [`map_page(virt, phys, flags)`](../src/memory/memory.c) : mappe une page virtuelle sur une page physique, gère l’initialisation de la table si besoin.
	- [`unmap_page(virt)`](../src/memory/memory.c) : retire le mapping d’une page virtuelle.
- **Limitation** : seules les zones identité (0x0-0xA00000) et higher-half (0xC0000000-0xC0C00000) sont supportées (16 tables max).


## 5. Allocation dynamique (kmalloc/kfree)

- **kmalloc** :
	- Utilise une liste chaînée de blocs (`MemBlock`), chaque bloc a un header (magic, taille, libre/occupé, next/prev).
	- Stratégie first-fit : cherche un bloc libre assez grand, sinon agrandit le heap.
	- Peut splitter un bloc trop grand.
	- Voir [`kmalloc()`](../src/memory/memory.c) et [`find_free_block()`](../src/memory/memory.c).
- **kfree** :
	- Marque le bloc comme libre, fusionne avec les blocs libres adjacents pour limiter la fragmentation.
	- Voir [`kfree()`](../src/memory/memory.c) et [`merge_free_blocks()`](../src/memory/memory.c).
- **ksize** : retourne la taille d’un bloc alloué ([`ksize()`](../src/memory/memory.c)).


## 6. Allocation virtuelle (vmalloc/vfree)

- **vmalloc** :
	- Alloue de la mémoire virtuelle alignée sur la page.
	- Pour chaque page virtuelle, alloue une page physique et la mappe.
	- Utilise aussi une liste chaînée de blocs (comme kmalloc, mais pas de split).
	- Voir [`vmalloc()`](../src/memory/memory.c).
- **vfree** :
	- Marque le bloc comme libre (ne libère pas les pages physiques dans cette implémentation simplifiée).
	- Voir [`vfree()`](../src/memory/memory.c).
- **vsize** : retourne la taille d’un bloc vmalloc ([`vsize()`](../src/memory/memory.c)).


## 7. Points importants

	- Pas de gestion fine de la fragmentation pour vmalloc (pas de split, pas de libération physique).
	- Pas de swap, ni de gestion avancée de la mémoire : tout est en RAM, pas de swap-out.
	- Limité à 64 Mo de RAM (16 tables de pages × 4 Mo).
	- Pas d’allocation dynamique de tables de pages : seules les zones prévues sont utilisables.

## 8. Schéma récapitulatif

```
Mémoire physique (bitmap) <-> Pagination (tables de pages) <-> Mémoire virtuelle
                         |                        |
                         |                        +---> kmalloc/kfree (heap kernel, fine)
                         |                        +---> vmalloc/vfree (heap virtuel, page-aligné)
                         |
                         +---> alloc_phys_page / free_phys_page
```

### À quoi sert le bitmap `phys_bitmap` ?

Le bitmap `phys_bitmap` sert à suivre l’état d’occupation de chaque page de la mémoire physique :

- **Chaque bit** du tableau représente une page physique (par exemple, 4 Ko) :
  - Bit à 0 : page libre.
  - Bit à 1 : page occupée (allouée).

**Pourquoi utiliser un bitmap (et ne gérer que des bits) ?**

- C’est très compact : 1 bit par page, donc pour 64 Mo de RAM (16 384 pages de 4 Ko), il ne faut que 2 Ko de bitmap.
- On n’a besoin que de savoir si une page est libre ou occupée : inutile de stocker plus d’informations.
- Cela permet de parcourir rapidement toutes les pages pour trouver une libre (allocation) ou marquer une page comme libérée (libération).

**Résumé :**

- Le bitmap est une table d’état minimale, efficace et adaptée à la gestion de la mémoire physique page par page.
- On ne se préoccupe que des bits car on ne gère que l’occupation (libre/occupé), pas d’autres métadonnées à ce niveau.
---

Pour plus de détails, voir les commentaires Doxygen dans [`src/memory/memory.c`](../src/memory/memory.c).
