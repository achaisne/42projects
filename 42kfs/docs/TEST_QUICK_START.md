# Guide de Démarrage Rapide - Tests Kernel

## Installation et Lancement

### 1. Compiler le kernel avec les tests
```bash
make
```

### 2. Lancer le kernel dans QEMU
```bash
make run
```

Ou avec le débogueur :
```bash
make debug
```

## Utilisation du Shell de Test (42sh)

Une fois le kernel démarré, vous verrez l'invite de commande :
```
42>
```

### Commandes Essentielles

#### Aide
```
help
```
Affiche toutes les commandes disponibles.

#### Lister les tests
```
test-list
```
Affiche tous les tests disponibles avec leur description.

### Tests Individuels

#### Test GDT (Architecture)
```
test-gdt
```
Vérifie la Global Descriptor Table, les sélecteurs de segments et les niveaux de privilège.

#### Test Stack
```
test-stack
```
Vérifie l'alignement, la direction de croissance et l'intégrité de la pile.

#### Test Mémoire
```
test-memory
```
Teste l'allocation de pages physiques/virtuelles et le mapping mémoire.

#### Test Allocateur
```
test-alloc
```
Teste kmalloc/vmalloc, kfree/vfree et détecte les fuites mémoire.

#### Test Interruptions
```
test-interrupts
```
Teste le système de signaux et la gestion des IRQ.

#### Test Exceptions
```
test-exceptions
```
Teste la gestion des exceptions CPU (breakpoint, overflow, etc.).

#### Test Syscalls
```
test-syscalls
```
Teste l'infrastructure des appels système (INT 0x80).

### Test Complet

Pour lancer **tous** les tests d'un coup :
```
test-all
```

⚠️ **Attention** : Cette commande lance tous les tests en séquence et peut prendre du temps.

## Interprétation des Résultats

### Codes de Sortie
- `[PASS]` ✅ : Test réussi
- `[FAIL]` ❌ : Test échoué
- `[WARN]` ⚠️  : Avertissement (test réussi mais avec réserves)
- `[INFO]` ℹ️  : Information
- `[SKIP]` ⏭️  : Test sauté (généralement pour des raisons de sécurité)

### Exemple de Sortie
```
========================================
         Stack Tests                    
========================================

--- Stack Alignment Test ---
ESP: 0x00107f8c
EBP: 0x00107fa8
ESP aligned to 4 bytes: YES
ESP aligned to 16 bytes: NO
EBP aligned to 4 bytes: YES
[PASS] Stack is properly aligned

--- Stack Growth Test ---
ESP before local variable: 0x00107f8c
ESP after local variable:  0x00107f88
Address of local variable: 0x00107f88
[PASS] Stack grows downward (as expected on x86)
       Stack grew by 4 bytes

========================================
      Stack Tests Complete              
========================================
```

## Commandes Utiles de Débogage

### Informations CPU
```
cpuid
```
Affiche le vendor CPU, famille, modèle et fonctionnalités (SSE, PAE, APIC, etc.).

### Dump de la Pile
```
print-kernel-stack
```
Affiche un hexdump de la pile kernel depuis ESP.

### Afficher les Registres
```
print-registers
```
Affiche les valeurs actuelles des registres CPU (EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP).

## Contrôle du Système

### Effacer l'écran
```
clear
```

### Redémarrer
```
reboot
```

### Arrêt Complet
```
halt
```

## Configuration

### Changer le Layout Clavier

#### QWERTY
```
layout qwerty
```

#### AZERTY (PC)
```
layout azerty
```

#### AZERTY (Mac)
```
layout azerty-mac
```

## Scénarios de Test Courants

### 1. Vérification Rapide au Boot
```
test-gdt
test-stack
test-memory
```

### 2. Test Complet du Système
```
test-all
```

### 3. Test Spécifique après Modification
Par exemple, après avoir modifié le gestionnaire de mémoire :
```
test-memory
test-alloc
```

### 4. Débogage d'une Exception
```
test-exceptions
print-kernel-stack
print-registers
```

## Problèmes Courants

### Le système crash pendant un test
- Certains tests (exceptions, page fault) peuvent être dangereux
- Les tests critiques sont marqués `[SKIP]` par défaut
- Vérifiez que les handlers d'exceptions sont bien installés

### Test échoue constamment
1. Vérifiez les logs détaillés du test
2. Utilisez `print-kernel-stack` et `print-registers` pour analyser
3. Consultez la documentation détaillée dans `TEST_DOCUMENTATION.md`

### Impossible de taper certains caractères
- Changez le layout clavier avec `layout <type>`
- Par défaut : QWERTY
- Pour Mac français : `layout azerty-mac`

## Documentation Complète

Pour plus de détails :
- **TEST_DOCUMENTATION.md** : Documentation exhaustive des tests
- **README.md** : Vue d'ensemble de la structure des tests
- **docs/** : Documentation générale du kernel

## Développement de Nouveaux Tests

Voir `TEST_DOCUMENTATION.md`, section "Développement de nouveaux tests".

## Support

Pour rapporter un bug ou contribuer :
- Vérifiez d'abord que le test est correct
- Créez une issue avec les logs complets
- Incluez la sortie de `cpuid` et `print-registers`

---

**Bon testing ! 🧪**
