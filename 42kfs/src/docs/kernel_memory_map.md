# Kernel Memory Map (i386 Multiboot)

## Virtual Memory Layout

```
0x00000000 ┌────────────────────────────────────────────────────────────┐
           │ Reserved / Unmapped (0-3GB)                                │
           │ (Future user-space processes will use this area)           │
0xBFFFFFFF └────────────────────────────────────────────────────────────┘
0xC0000000 ┌────────────────────────────────────────────────────────────┐
           │ KERNEL SPACE START                                         │
           │ - Direct mapped kernel code/data (0xC0000000-0xC0100000)   │
           │ - Kernel heap (kmalloc area, physically contiguous)        │
           │   0xC0100000 - 0xC0A00000 (9 MB)                           │
0xC0A00000 └────────────────────────────────────────────────────────────┘
           │ ...                                                        │
0xD0000000 ┌────────────────────────────────────────────────────────────┐
           │ VMALLOC AREA (physically non-contiguous)                   │
           │ - Used for large kernel allocations                        │
           │ - Physical pages may be scattered in RAM                   │
0xF0000000 └────────────────────────────────────────────────────────────┘
           │ ...                                                        │
0xFFFFFFFF └────────────────────────────────────────────────────────────┘
```

## Memory Allocation APIs

### Layer 1: Physical Memory Manager (PMM)
```c
uint32_t alloc_phys_page(void);  // Allocate 4KB physical page
void free_phys_page(uint32_t);   // Free physical page
```
- **Returns**: Physical address (e.g., 0x00100000)
- **Usage**: Low-level page allocation
- **Implementation**: Bitmap-based page frame allocator

### Layer 2: Virtual Memory Manager (VMM)
```c
void map_page(uint32_t virt, uint32_t phys, uint32_t flags);
void unmap_page(uint32_t virt);
```
- **Purpose**: Map virtual addresses to physical pages
- **Usage**: Called by kmalloc/vmalloc internally

### Layer 3a: Kernel Heap (physically contiguous)
```c
void *kmalloc(uint32_t size);    // Returns: 0xC0100000+
void kfree(void *ptr);           // No-op (bump allocator)
uint32_t ksize(void *ptr);       // Returns 0 (not supported)
void *kbrk(uint32_t increment);  // Expand kernel heap
```
- **Virtual range**: 0xC0100000 - 0xC0A00000 (9 MB)
- **Physical**: Contiguous pages
- **Usage**: Kernel structures, DMA buffers, driver data
- **Limitation**: Bump allocator (no real free)

### Layer 3b: Virtual Kernel Memory (physically non-contiguous)
```c
void *vmalloc(uint32_t size);    // Returns: 0xD0000000+
void vfree(void *ptr);           // No-op (bump allocator)
uint32_t vsize(void *ptr);       // Returns 0 (not supported)
void *vbrk(uint32_t increment);  // Expand vmalloc area
```
- **Virtual range**: 0xD0000000 - 0xF0000000 (512 MB)
- **Physical**: Non-contiguous pages (scattered in RAM)
- **Usage**: Large kernel allocations, caches, buffers
- **Advantage**: Can allocate large areas even with fragmented RAM
- **Limitation**: Cannot be used for DMA (not physically contiguous)

## When to use what?

| Use Case | Function | Why |
|----------|----------|-----|
| Small kernel struct | `kmalloc()` | Fast, physically contiguous |
| DMA buffer | `kmalloc()` | Requires physical contiguity |
| Large kernel buffer (>1MB) | `vmalloc()` | Avoids physical fragmentation |
| Page tables | `alloc_phys_page()` | Need physical address |
| Driver data | `kmalloc()` | Fast access, often needs DMA |

## Physical Memory Layout


```
┌──────────────────────────────────────────────────────────────────────────────┐
│                         Mémoire physique i386 (4 GiB)                       │
├───────────────┬───────────────┬───────────────┬───────────────────────────────┤
│ Adresse       │ Taille        │ Composant     │ Sous-composants               │
├───────────────┼───────────────┼───────────────┼───────────────────────────────┤
│ 0x00000000    │ 1 Ko          │ IVT           │ Table vecteurs interruptions  │
│ 0x00000400    │ 256 o         │ BDA           │ BIOS Data Area                │
│ 0x00000500    │ ...           │ BIOS/Legacy   │ Données BIOS, extensions      │
│ 0x00007C00    │ 512 o         │ Boot sector   │ (MBR, rarement utilisé GRUB)  │
│ 0x00008000    │ ~1-2 Ko       │ GDT/IDT       │ GDT (Global Descriptor Table),│
│               │               │               │ IDT (Interrupt Descriptor Tbl)│
│ 0x000A0000    │ 128 Ko        │ VGA RAM       │ Mémoire vidéo                 │
│ 0x000C0000    │ 256 Ko        │ BIOS ROM      │ Extensions, VGA BIOS, etc.    │
│ 0x000F0000    │ 64 Ko         │ BIOS ROM      │ BIOS principal                │
│ 0x00100000    │ ~1-2 Mo       │ Kernel ELF    │ .text, .data, .bss, .rodata   │
│               │               │               │ (code, données, zéros)        │
│ 0x00200000    │ variable      │ Multiboot Info│ Structure Multiboot           │
│ 0x00210000    │ variable      │ Modules       │ initrd, ramdisk, etc.         │
│ 0x01000000    │ variable      │ Kernel Heap   │ Allocations dynamiques        │
│ 0x0F000000    │ 16-64 Ko      │ Kernel Stack  │ Pile du kernel (par CPU)      │
│ 0x10000000    │ ...           │ (libre/user)  │ (future userland, mmap, etc.) │
└───────────────┴───────────────┴───────────────┴───────────────────────────────┘

Vue graphique (adresses à gauche, haut = adresses basses) :

0x00000000 ┌────────────────────────────────────────────────────────────┐
           │ IVT (Interrupt Vector Table, 1 Ko)                        │
0x00000400 │ BDA (BIOS Data Area, 256 o)                               │
           │ BIOS/Legacy data                                          │
0x00007C00 │ Boot sector (MBR)                                         │
0x00008000 │ GDT (Global Descriptor Table, ~64-256 o)                  │
           │ IDT (Interrupt Descriptor Table, ~2 Ko)                   │
0x000A0000 │ VGA RAM (128 Ko)                                          │
0x000C0000 │ BIOS ROM, extensions (256 Ko)                             │
0x000F0000 │ BIOS principal (64 Ko)                                    │
0x00100000 │ KERNEL ELF (code, .text, .data, .bss, .rodata)            │
           │   ├─ .text (code)                                         │
           │   ├─ .rodata (constantes)                                 │
           │   ├─ .data (données init.)                                │
           │   └─ .bss (zéros)                                         │
           │ Multiboot Info struct                                     │
           │ Multiboot modules (initrd, ramdisk, etc.)                 │
           │ Kernel Heap (allocations dynamiques)                      │
           │ Kernel Stack (pile du kernel, par CPU)                    │
           │ (future userland, mmap, etc.)                             │
0xFFFFFFFF └────────────────────────────────────────────────────────────┘


Légende :
- IVT : Table des vecteurs d'interruptions (256 entrées x 4 octets)
- BDA : BIOS Data Area (données BIOS, ports, etc.)
- GDT : Global Descriptor Table (descripteurs de segments, typiquement 64-256 octets)
- IDT : Interrupt Descriptor Table (descripteurs d'interruptions, 2 Ko pour 256 entrées)
- VGA RAM : mémoire vidéo (mode texte/graphique)
- BIOS ROM : code BIOS, extensions, VGA BIOS
- Kernel ELF : binaire du kernel (sections ELF)
- Multiboot Info : structure passée par GRUB
- Modules : modules Multiboot (initrd, ramdisk, etc.)
- Kernel Heap : zone d'allocation dynamique (malloc/kmalloc)
- Kernel Stack : pile du kernel (croît vers le bas)


## Détail des principaux composants


### BIOS et zones basses (0x00000000 - 0x000FFFFF)
- **IVT (0x00000000 - 0x000003FF)** : Table des vecteurs d'interruptions (256 x 4 octets)
- **BDA (0x00000400 - 0x000004FF)** : BIOS Data Area (infos matérielles)
- **GDT (0x00008000 typique, ~64-256 o)** : Global Descriptor Table (segments)
- **IDT (0x00008100 typique, ~2 Ko)** : Interrupt Descriptor Table (interruptions)
- **BIOS/Legacy (0x00000500 - 0x0009FFFF)** : Données diverses BIOS, extensions
- **VGA RAM (0x000A0000 - 0x000BFFFF)** : Mémoire vidéo (mode texte/graphique)
- **BIOS ROM (0x000C0000 - 0x000FFFFF)** : Code BIOS, extensions, VGA BIOS

### Bootloader (GRUB, 0x00080000+)
- Charge le kernel, place la structure Multiboot, charge les modules

### Kernel ELF (0x00100000+)
- **.text** : Code exécutable du kernel
- **.rodata** : Constantes en lecture seule
- **.data** : Données initialisées
- **.bss** : Données non initialisées (zéros)

### Multiboot Info Struct & Modules
- **Multiboot Info** : Structure passée par GRUB (infos mémoire, modules, cmdline)
- **Modules** : initrd, ramdisk, etc.

### Kernel Heap (0x01000000+)
- Zone d'allocation dynamique (malloc/kmalloc)

### Kernel Stack (0x0F000000+)
- Pile du kernel (croît vers le bas, typiquement 16-64 Ko par CPU)

### (Futur) Userland
- Espace réservé pour les applications utilisateur, mmap, etc.



## Tableau récapitulatif

| Composant         | Adresse de début   | Taille typique      | Sous-composants principaux         |
|-------------------|--------------------|---------------------|------------------------------------|
| IVT               | 0x00000000         | 1 Ko                | Table vecteurs interruptions       |
| BDA               | 0x00000400         | 256 o               | BIOS Data Area                     |
| GDT               | 0x00008000 typique | 64-256 o            | Descripteurs de segments           |
| IDT               | 0x00008100 typique | ~2 Ko               | Descripteurs d'interruptions       |
| BIOS/Legacy       | 0x00000500         | ~640 Ko             | Données BIOS, extensions           |
| VGA RAM           | 0x000A0000         | 128 Ko              | Mémoire vidéo                      |
| BIOS ROM          | 0x000C0000         | 320 Ko              | BIOS principal, extensions         |
| Bootloader (GRUB) | 0x00080000+        | 32 Ko               | Code bootloader                    |
| Kernel ELF        | 0x00100000+        | ~512 Ko - 2 Mo      | .text, .data, .bss, .rodata        |
| Multiboot Info    | 0x00200000+        | variable            | Structure Multiboot                |
| Modules           | 0x00210000+        | variable            | initrd, ramdisk, etc.              |
| Kernel Heap       | 0x01000000+        | variable            | Allocations dynamiques             |
| Kernel Stack      | 0x0F000000+        | 16-64 Ko            | Pile du kernel (par CPU)           |
| (Userland)        | 0x10000000+        | variable            | Applications utilisateur           |



## Notes spécifiques à KFS

- La GDT et l'IDT sont généralement allouées par le kernel lors de l'init, souvent dans la mémoire basse (ex : 0x8000 pour la GDT, 0x8100 pour l'IDT), ou dans une section dédiée du binaire kernel.
- Le kernel est chargé à 1 MiB (0x00100000) par GRUB.
- La structure Multiboot et les modules sont placés juste après le kernel.
- La heap du kernel commence après la fin du binaire ELF (adresse alignée).
- La stack du kernel est initialisée très haut en mémoire pour éviter les collisions avec la heap.
- Les adresses exactes peuvent varier selon la configuration du linker (`linker.ld`) et l'init du kernel.


---

> Ce schéma est une vue enrichie et peut évoluer avec l'ajout de la gestion mémoire, du multitâche, ou du support userland.