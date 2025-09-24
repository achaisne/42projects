# Instructions de pratiques de codage C pour les agents IA

Ces règles s’appliquent à toute contribution générée par une IA dans ce dépôt C. Elles servent de guide de style et de lintage pour garantir la qualité, la lisibilité et la maintenabilité du code.

## 1. Style général
- Respecter l’indentation à 4 espaces, jamais de tabulations.
- Limiter la longueur des lignes à 80 caractères.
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
- Utiliser des commentaires Doxygen pour les fonctions et structures publiques.
- Ajouter des commentaires pour expliquer les parties complexes ou non triviales du code.
- Ne pas commenter l’évidence ou le trivial.

## 7. Headers et inclusion
- Toujours protéger les headers avec des include guards (`#ifndef`, `#define`, `#endif`).
- Inclure uniquement ce qui est nécessaire.
- Ne jamais inclure un fichier source `.c`.

## 8. Compilation et portabilité
- Le code doit compiler sans warnings avec `-Wall -Wextra -Werror`.
- Éviter les extensions non standard du C.
- Privilégier le C99 sauf indication contraire.

## 9. Tests et robustesse
- Prévoir des tests unitaires pour toute nouvelle fonctionnalité critique.
- Toujours valider les entrées utilisateur ou externes.

## 10. Spécificités kernel/OS
- Ne jamais utiliser de fonctions de la libc standard non autorisées.
- Respecter les contraintes d’environnement bas niveau (pas d’allocation dynamique si proscrite, pas d’I/O standard, etc).

---

Ces règles sont obligatoires pour toute génération de code C dans ce dépôt.
