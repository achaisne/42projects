# RAM Layout avant activation du Paging (i386)

> Date: 2 novembre 2025
>
> Ce document décrit l'organisation typique de la RAM sur un PC i386 avant l'activation du paging (MMU désactivée).
> Les adresses et tailles sont indicatives et peuvent varier selon le BIOS et le bootloader.

## 🧠 Tableau des segments mémoire

| Adresse         | Taille         | Segment / Usage                        | Description                                                                 |
|-----------------|---------------|----------------------------------------|-----------------------------------------------------------------------------|
| 0x00000000      | 1 Ko          | **IVT** (Interrupt Vector Table)       | 256 entrées de 4 octets pour les interruptions (BIOS)                       |
| 0x00000400      | 256 octets    | **BIOS Data Area**                     | Variables du BIOS (horloge, clavier, etc.)                                  |
| 0x00000500      | ~1,5 Ko       | **Zone libre / extensions BIOS**       | Utilisée par certains BIOS pour des extensions                              |
| 0x00007C00      | 512 octets    | **Boot Sector**                        | Secteur de boot chargé par le BIOS                                          |
| 0x00000800      | ~7 Ko         | **Zone libre / extensions BIOS**       | Utilisée par certains BIOS                                                  |
| 0x000A0000      | 128 Ko        | **Mémoire vidéo (VGA)**                | Framebuffer VGA, CGA, EGA, etc.                                             |
| 0x000C0000      | 128 Ko        | **BIOS ROM**                           | ROM vidéo, extensions optionnelles                                          |
| 0x000E0000      | 128 Ko        | **BIOS ROM**                           | BIOS principal                                                              |
| 0x00100000      | ...           | **RAM principale**                     | Début de la mémoire "haute" (au-delà de 1 MiB)                              |

---


## 📋 Détail des principaux segments et usage dans le kernel



### 1. **0x00000000 – 0x000003FF** : IVT (Interrupt Vector Table)

- **Taille** : 1 Ko
- **Usage** : Table des vecteurs d’interruptions (BIOS, mode réel)
- **Accès kernel** :
	- Lecture possible pour récupérer l’état des interruptions au boot (rarement utilisé dans le kernel, sauf pour debug bas niveau)
	- Écriture déconseillée, réservé au BIOS
	- Module concerné : Aucun module kernel n’écrit ici


### 2. **0x00000400 – 0x000004FF** : BIOS Data Area

- **Taille** : 256 octets
- **Usage** : Variables du BIOS (état clavier, timer, etc.)
- **Accès kernel** :
	- Lecture possible pour récupérer l’état du matériel au boot (ex: clavier, timer)
	- Écriture déconseillée
	- Module concerné : Aucun accès direct dans le kernel, sauf debug


### 3. **0x00000500 – 0x00007BFF** : Zone libre / extensions BIOS

- **Taille** : ~30 Ko
- **Usage** : Utilisée par certains BIOS pour des extensions ou des buffers
- **Accès kernel** :
	- Lecture/écriture possible mais déconseillée (risque d’écraser des données BIOS)
	- Module concerné : Aucun accès dans le kernel


### 4. **0x00007C00 – 0x00007DFF** : Boot Sector

- **Taille** : 512 octets
- **Usage** : Secteur de boot chargé par le BIOS (ex: GRUB, stage1)
- **Accès kernel** :
	- Lecture possible pour debug du bootloader
	- Écriture inutile, le bootloader est déjà chargé
	- Module concerné : Aucun accès dans le kernel


### 5. **0x000A0000 – 0x000BFFFF** : Mémoire vidéo

- **Taille** : 128 Ko
- **Usage** : Framebuffer VGA, CGA, EGA
- **Accès kernel** :
	- Lecture/écriture directe pour afficher des caractères ou lire l’état vidéo
	- Modules concernés : `src/driver/screen/`, `src/lib/printk.c` (affichage texte, TTY)
	- Exemple : écrire dans 0xB8000 pour afficher du texte en mode texte


### 6. **0x000C0000 – 0x000FFFFF** : BIOS ROM

- **Taille** : 256 Ko
- **Usage** : ROM vidéo, extensions optionnelles, BIOS principal
- **Accès kernel** :
	- Lecture possible pour récupérer des informations sur le matériel
	- Écriture impossible (ROM)
	- Module concerné : Aucun accès direct dans le kernel


### 7. **0x00100000 et plus** : RAM principale (mémoire haute)

- **Taille** : dépend de la machine (ex: 4 Go max sur i386)
- **Usage** : Zone où le bootloader charge le kernel (souvent à 0x100000 = 1 MiB)
- **Accès kernel** :
	- Lecture/écriture totale : c’est ici que le kernel s’exécute et alloue ses structures
	- Les sections `.text`, `.data`, `.bss`, stack, heap sont toutes dans cette zone
	- Modules concernés :
		- `src/kernel.c` : point d’entrée, initialisation
		- `src/memory/memory.c` : gestion de la mémoire, allocation dynamique (kmalloc, kfree)
		- `src/process/` : gestion des processus, contextes, piles
		- `src/interrupt/` : tables d’interruptions, gestion du mapping
	- **Exemples d’utilisation** :
		- Le kernel lit/écrit dans `.data` et `.bss` pour ses variables globales
		- Le heap kernel (kmalloc) alloue dynamiquement dans la mémoire haute
		- Les stacks des processus sont placées dans la mémoire haute
		- Les tables de pages (paging) sont créées ici avant activation du MMU
		- Les buffers d’E/S, structures de gestion, etc. sont tous dans cette zone

#### Détail des sous-segments dans la mémoire haute (selon linker.ld)

| Section      | Adresse de départ | Usage dans le kernel                          |
|--------------|-------------------|-----------------------------------------------|
| .text        | 0x00100000+       | Code exécutable du kernel                     |
| .rodata      | après .text       | Données constantes (messages, tables, etc.)   |
| .data        | après .rodata     | Variables globales initialisées               |
| .bss         | après .data       | Variables globales non initialisées           |
| stack        | après .bss        | Pile du kernel, piles des processus           |
| heap         | après stack       | Allocations dynamiques (kmalloc, etc.)        |

**Accès** :
	- `.text` : lecture/écriture impossible (code exécutable, lecture seule)
	- `.rodata` : lecture seule
	- `.data` : lecture/écriture
	- `.bss` : lecture/écriture
	- stack/heap : lecture/écriture

**Modules concernés** :
	- `src/memory/memory.c` : allocation, mapping, gestion du heap
	- `src/process/process.c` : gestion des piles, contextes
	- `src/kernel.c` : initialisation, accès aux variables globales
	- `src/interrupt/` : gestion des tables et buffers

**Remarque** :
	- Avant le paging, toutes ces zones sont accessibles en adressage physique direct
	- Après activation du paging, le kernel peut réorganiser ces mappings pour isoler les espaces kernel/user

---


## 🧩 Résumé visuel


```text
0x00000000 ──┬─> IVT (1 Ko)
0x00000400 ──┬─> BIOS Data Area (256 o)
0x00000500 ──┬─> Zone libre/extensions BIOS (~30 Ko)
0x00007C00 ──┬─> Boot Sector (512 o)
0x000A0000 ──┬─> Mémoire vidéo (128 Ko)
0x000C0000 ──┬─> BIOS ROM (256 Ko)
0x00100000 ──┬─> RAM principale (kernel, etc.)
```

---


## ⚠️ Points à retenir


- **Avant le paging**, tout accès mémoire est direct (pas de translation d’adresse).
- Les adresses sont physiques, et le kernel doit éviter d’écraser les zones réservées (BIOS, vidéo, etc.).
- Le bootloader (ex: GRUB) charge le kernel dans la RAM haute (1 MiB et plus).
- Dès que le kernel active le paging, il peut réorganiser l’espace mémoire (mapping virtuel).
- La mémoire haute est le terrain de jeu du kernel : code, données, heap, stack, processus, tout est ici avant le paging.
- Les modules du kernel interagissent principalement avec la mémoire haute pour toutes les opérations système.

---


> Pour toute question ou adaptation à ton projet, modifie ce fichier ou demande plus de détails !