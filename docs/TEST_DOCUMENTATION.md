# Kernel Test Suite

Suite de tests exhaustifs pour le kernel ft_kfs. Ces tests permettent de valider l'implémentation des différentes composantes du kernel.

## Structure des tests

```
test_tools/
├── 42sh/              # Shell de test interactif
├── gdt/               # Tests de la Global Descriptor Table
├── stack/             # Tests de la pile kernel
├── memory/            # Tests de gestion mémoire
├── interrupts/        # Tests d'interruptions et exceptions
├── syscalls/          # Tests des appels système
└── test_suite.c/h     # Suite de tests centrale
```

## Lancement des tests depuis le shell 42sh

Une fois le kernel lancé, vous pouvez accéder au shell interactif `42sh` qui permet de lancer les tests.

### Commandes de test disponibles

#### Afficher l'aide
```
help
```

#### Lister tous les tests disponibles
```
test-list
```

#### Lancer tous les tests
```
test-all
```
⚠️ **Attention** : Lance tous les tests en séquence. Peut prendre du temps.

### Tests individuels

#### Tests d'architecture

##### Test GDT (Global Descriptor Table)
```
test-gdt
```
Vérifie :
- Structure de la GDT
- Sélecteurs de segments (CS, DS, ES, FS, GS, SS)
- Niveaux de privilège (Ring 0/3)
- Entrées de la GDT et leur configuration

##### Test Stack
```
test-stack
```
Vérifie :
- Alignement de la pile (4 bytes, 16 bytes)
- Direction de croissance (vers le bas sur x86)
- Chaîne des frame pointers
- Limites de la pile
- Dump hexadécimal de la pile

#### Tests de mémoire

##### Test Memory (gestion mémoire physique/virtuelle)
```
test-memory
```
Vérifie :
- Allocation/libération de pages physiques
- Allocation/libération de pages virtuelles
- Mapping/unmapping de pages
- Intégrité des allocations

##### Test Alloc (allocateurs kmalloc/vmalloc)
```
test-alloc
```
Vérifie :
- kmalloc/kfree
- vmalloc/vfree
- ksize/vsize
- kbrk/vbrk
- Alignement des allocations
- Détection de fuites mémoire

#### Tests d'interruptions et exceptions

##### Test Interrupts (IRQ et signaux)
```
test-interrupts
```
Vérifie :
- Système de signaux (SIGINT, SIGUSR1, etc.)
- Enregistrement de handlers
- Déclenchement de signaux
- Files d'attente de signaux
- Dispatch des signaux en attente

##### Test Exceptions (exceptions CPU)
```
test-exceptions
```
Vérifie :
- Gestion des exceptions CPU
- Breakpoint (INT 3)
- Overflow (INTO)
- Division par zéro
- Handlers d'exceptions

⚠️ **Note** : Certains tests dangereux (invalid opcode, page fault) sont désactivés pour éviter les crashes.

#### Tests des appels système

##### Test Syscalls
```
test-syscalls
```
Vérifie :
- Infrastructure des syscalls (INT 0x80)
- sys_write vers stdout/stderr
- sys_read (stub)
- Validation des descripteurs de fichiers
- Gestion des erreurs

## Autres commandes du shell

### Informations système
```
cpuid                  # Affiche CPU vendor, family, model, features
print-kernel-stack     # Dump hexadécimal de la pile kernel
print-registers        # Affiche les registres CPU (EAX, EBX, ECX, etc.)
```

### Contrôle du système
```
clear                  # Efface l'écran
reboot                 # Redémarre la machine
halt                   # Arrêt complet de la machine
```

### Configuration
```
layout qwerty          # Change le layout clavier en QWERTY
layout azerty          # Change le layout clavier en AZERTY (PC)
layout azerty-mac      # Change le layout clavier en AZERTY (Mac)
```

## Développement de nouveaux tests

### Ajouter un nouveau test

1. **Créer les fichiers de test** dans le dossier approprié :
   - `src/test_tools/<category>/<test_name>_test.h`
   - `src/test_tools/<category>/<test_name>_test.c`

2. **Implémenter la fonction de test** :
```c
void test_my_feature(void)
{
    printk("\n--- My Feature Test ---\n");
    
    // Test implementation
    
    if (/* test passed */)
    {
        printk("[PASS] Test description\n");
    }
    else
    {
        printk("[FAIL] Test description\n");
    }
}
```

3. **Ajouter le test à test_suite.h** :
```c
#include "test_tools/<category>/<test_name>_test.h"
```

4. **Ajouter la commande au shell** dans `42sh/shell.c` :
```c
else if (!strcmp((const char *)buf, "test-myfeature"))
{
    test_my_feature();
}
```

5. **Mettre à jour l'aide** dans `shell_help()` et `test_list_suites()`.

### Bonnes pratiques

- ✅ **Format de sortie** : Utiliser `[PASS]`, `[FAIL]`, `[WARN]`, `[INFO]`, `[SKIP]`
- ✅ **Sections claires** : Séparer les tests avec des titres `--- Test Name ---`
- ✅ **Tests non destructifs** : Éviter les tests qui peuvent crasher le système
- ✅ **Messages informatifs** : Expliquer ce qui est testé et pourquoi
- ✅ **Nettoyage** : Libérer toute ressource allouée pendant le test
- ✅ **Documentation** : Documenter les fonctions avec Doxygen

### Macros utiles pour les tests

```c
// Affichage avec couleurs (printk supporte %Cxx)
printk("%C0A[PASS]%C07 Test passed\n");  // Vert
printk("%C0C[FAIL]%C07 Test failed\n");  // Rouge
printk("%C0E[WARN]%C07 Warning\n");      // Jaune
printk("%C09[INFO]%C07 Information\n");  // Bleu

// Assert-like pattern
if (condition)
{
    printk("[PASS] %s\n", description);
}
else
{
    printk("[FAIL] %s (expected: %d, got: %d)\n", 
           description, expected, actual);
}
```

## Architecture des tests

### Test Suite centrale

`test_suite.c/h` centralise tous les tests et fournit :
- `test_all()` : Lance tous les tests en séquence
- `test_list_suites()` : Liste tous les tests disponibles

### Tests par catégorie

Chaque catégorie de tests est dans son propre dossier :
- **gdt/** : Architecture CPU (segmentation)
- **stack/** : Gestion de la pile
- **memory/** : Gestion mémoire (physique, virtuelle, allocateurs)
- **interrupts/** : IRQ, signaux, exceptions CPU
- **syscalls/** : Appels système (INT 0x80)

### Shell de test (42sh)

Le shell `42sh` fournit :
- Interface interactive pour lancer les tests
- Commandes de débogage (cpuid, print-stack, print-registers)
- Contrôle du système (reboot, halt, clear)
- Configuration (keyboard layouts)

## Notes importantes

⚠️ **Tests destructifs** : Certains tests (page fault, invalid opcode) sont volontairement désactivés car ils peuvent crasher le kernel. Ils doivent être testés dans un environnement contrôlé.

⚠️ **Ordre d'exécution** : L'ordre des tests dans `test_all()` est important. Les tests de base (GDT, stack) sont exécutés en premier.

⚠️ **État du système** : Certains tests peuvent modifier l'état du système (allocations mémoire, signaux). Prévoir un nettoyage approprié.

## Compilation

Les tests sont compilés automatiquement avec le kernel. Pour compiler :
```bash
make
```

Pour lancer le kernel avec les tests :
```bash
make debug
```

## Exemples d'utilisation

### Vérifier la GDT et la stack au démarrage
```
test-gdt
test-stack
```

### Tester l'allocateur mémoire
```
test-alloc
test-memory
```

### Tester tout le système d'interruptions
```
test-interrupts
test-exceptions
test-syscalls
```

### Lancer une suite complète
```
test-all
```

## Contribution

Pour contribuer de nouveaux tests :
1. Suivre les conventions de codage C du projet
2. Respecter le format des messages de test
3. Documenter les fonctions avec Doxygen
4. Ajouter la commande au shell
5. Mettre à jour cette documentation
