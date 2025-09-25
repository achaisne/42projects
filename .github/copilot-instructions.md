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
- Inclure uniquement ce qui est nécessaire.
- Ne jamais inclure un fichier source `.c`.

## 8. Compilation et portabilité
- Le code doit compiler sans warnings avec `-Wall -Wextra -Werror`.
- Éviter les extensions non standard du C.
- Privilégier le C99 sauf indication contraire.

## 9. Tests et robustesse
- Toujours valider les entrées utilisateur ou externes.

## 10. Spécificités kernel/OS
- Ne jamais utiliser de fonctions de la libc standard non autorisées.
- Respecter les contraintes d’environnement bas niveau (pas d’allocation dynamique si proscrite, pas d’I/O standard, etc).

## 11. Bonnes pratiques pour les #define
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
