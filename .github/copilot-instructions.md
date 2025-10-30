# Instructions de pratiques de codage C pour les agents IA

Ces règles s’appliquent à toute contribution générée par une IA dans ce dépôt C. Elles servent de guide de style et de lintage pour garantir la qualité, la lisibilité et la maintenabilité du code.

## 0. Spécificités kernel i386
- Le développement concerne un kernel pour l’architecture i386 (32 bits).
- Toujours privilégier les types entiers fixes du C99 : `uint8_t`, `uint16_t`, `uint32_t`, `int8_t`, `int16_t`, `int32_t` pour la clarté et la portabilité du code.
- Utiliser le type `bool` (C99) pour les valeurs booléennes, au lieu de `int` avec 1 ou 0.
- Pour les pointeurs, utiliser les types `uintptr_t` ou `intptr_t` pour les conversions entre pointeurs et entiers.
- Utiliser la valeur NULL pour désigner les pointeurs nuls.
- Les réimplémentations de fonctions standard (comme `memcpy`, `memset`, `strlen`, etc.) doivent être conformes aux spécifications standards, et utiliser les bonnes signatures.

## 1. Style général
- Respecter l’indentation à 4 espaces, jamais de tabulations.
- Limiter la longueur des lignes à 120 caractères.
- Toujours utiliser des accolades `{}` même pour les blocs d’une seule ligne.
- Séparer les fonctions par au moins une ligne vide.

## 2. Nommage
- Les noms de fonctions et de variables doivent être explicites et en snake_case.
- Les constantes doivent être en MAJUSCULES_AVEC_UNDERSCORE.
- Les types (struct, enum, typedef) doivent être en PascalCase.
- Les fichiers header doivent avoir l’extension `.h` et les fichiers source `.c`.

## 3. Fonctions
- Une fonction = une responsabilité.
- Les fonctions ne doivent pas dépasser 40 lignes (hors commentaires).
- Toujours documenter le rôle, les paramètres et la valeur de retour d’une fonction en commentaire Doxygen.
- Préférer les fonctions statiques si elles ne sont utilisées que dans un seul fichier.

## 4. Gestion de la mémoire
- Toujours vérifier le retour de malloc/calloc/realloc.
- Libérer toute ressource allouée dynamiquement.
- Éviter les fuites mémoire et les double free.

## 5. Gestion des erreurs
- Toujours vérifier les valeurs de retour des fonctions système ou critiques.
- Utiliser des codes d’erreur explicites (enum ou defines).
- Ne jamais masquer une erreur silencieusement.

## 6. Commentaires
- Les commentaires doivent être en anglais.
- Utiliser des commentaires Doxygen pour les fonctions et structures publiques.
- Ajouter des commentaires pour expliquer les parties complexes ou non triviales du code.
- Ne pas commenter l’évidence ou le trivial.

## 7. Headers et inclusion
- Toujours protéger les headers avec des "#pragma once".
- Inclure uniquement les headers nécessaires.
- Préférer les forward declarations quand c'est possible.

### 7.1. Ordre des éléments dans un header `.h`
Respecter l'ordre suivant pour organiser le contenu d'un fichier header :
1. **Protection du header** : `#pragma once` (ou include guard si besoin)
2. **Includes nécessaires** : inclure uniquement les headers indispensables
3. **Définitions de macros et constantes globales** : `#define` partagées, avec commentaires
4. **Typedef, enums, structs** : types publics (PascalCase)
5. **Déclarations de fonctions** : prototypes publics, documentés Doxygen
6. **Variables externes** : uniquement si nécessaire

Exemple :
```c
#pragma once

#include <stdint.h>
#include "memory.h" // Only if needed

#define PAGE_SIZE 4096  ///< Memory page size
```

### 7.2. Ordre des éléments dans un fichier source `.c`
Respecter l'ordre suivant pour organiser le contenu d'un fichier source :
1. **Includes nécessaires** : headers standards et du projet, uniquement ce qui est indispensable
2. **Macros locales** : macros internes au module, juste après les includes
3. **Constantes locales** : constantes locales (static const, etc.) propres au module
4. **Variables globales statiques** : variables globales statiques (visibles uniquement dans ce fichier)
5. **Déclarations de fonctions statiques** : prototypes des fonctions statiques internes, si utilisées avant leur définition
6. **Implémentations des fonctions** :
   - Fonctions publiques (exportées via le header)
   - Fonctions statiques internes (helpers, etc.)
7. **Commentaires Doxygen** : documenter chaque fonction publique et structure complexe

Exemple :
```c
#include "memory.h"
#include <stdint.h>

#define LOCAL_HELPER(x) ((x) * 2) // Macro interne au module

static const uint32_t DEFAULT_SIZE = 1024;

static int internal_counter = 0;

static void helper_function(void);

/**
 * @brief Initializes the memory manager.
 * @return true on success, false on failure.
 */
bool memory_init(void) {
	// ...code...
}

static void helper_function(void) {
	// ...code...
}
```

## 8. Compilation et standards
- Le code doit compiler sans warnings avec `-Wall -Wextra -Werror`.
- Éviter les extensions non standard du C.
- Privilégier le C99 sauf indication contraire.

## 9. Tests et robustesse
- Toujours valider les entrées utilisateur ou externes.

## 10. Spécificités kernel/OS
- Ne jamais utiliser de fonctions de la libc standard non autorisées.
- Respecter les contraintes d'environnement bas niveau (pas d'allocation dynamique si proscrite, pas d'I/O standard, etc).

## 9. Tests et robustesse
- Toujours valider les entrées utilisateur ou externes.

## 10. Spécificités kernel/OS



- Ne jamais utiliser de fonctions de la libc standard non autorisées.
- Respecter les contraintes d’environnement bas niveau (pas d’allocation dynamique si proscrite, pas d’I/O standard, etc).

## 11. Bonnes pratiques pour les define

- Les constantes globales (valeurs, flags, tailles, etc.) doivent être placées dans les fichiers header (.h) dédiés à la configuration ou à l’API publique, pour qu’elles soient accessibles partout où nécessaire.
- Les macros internes à un module (utilisées uniquement dans un fichier source) doivent être placées en haut du fichier source (.c) concerné, juste après les #include.
- Utiliser des noms explicites en MAJUSCULES_AVEC_UNDERSCORE pour les constantes et macros, comme PAGE_SIZE, KERNEL_SPACE_START.
- Ajouter un commentaire pour expliquer la signification de chaque macro non triviale.
- Éviter les macros de fonction si possible, préférer les fonctions static inline pour plus de sécurité et de typage.
- Les constantes partagées → dans les headers.
- Les macros locales → dans le source.
- Toujours documenter et nommer explicitement.

Exemple :
```c
// Dans memory.h
#define PAGE_SIZE 4096  ///< Taille d'une page mémoire

// Dans memory.c
#define LOCAL_HELPER(x) ((x) * 2) // Macro interne au module
```

---

Ces règles sont obligatoires pour toute génération de code C dans ce dépôt.
