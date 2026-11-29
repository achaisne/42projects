# Test des nouvelles fonctionnalités interrupts

Ce répertoire contient les tests pour les nouvelles fonctionnalités d'interruptions, signaux et I/O implémentées.

## Fichiers de test

### `interrupt_test.c` / `interrupt_test.h`

Suite de tests complète pour valider les nouvelles fonctionnalités :

- **Test du système de signaux** : Enregistrement, envoi, planification et dispatch de signaux
- **Test des layouts clavier** : Commutation dynamique QWERTY/AZERTY
- **Test des fonctions I/O** : `getchar()`, `putchar()`, `get_line()`
- **Test des fonctionnalités de panic** : Sauvegarde de registres et stack trace

## Utilisation

Pour exécuter tous les tests :

```c
#include "test_tools/interrupt_test.h"

// Dans kernel_main() ou une fonction de test
run_all_interrupt_tests();
```

## Tests individuels

Vous pouvez également exécuter les tests individuellement :

```c
test_signal_system();      // Test du système de signaux
test_keyboard_layout();    // Test des layouts clavier
test_io_functions();       // Test des fonctions I/O (interactif)
test_panic_features();     // Test des fonctionnalités de panic
```

## Résultat attendu

```
╔════════════════════════════════════════════════════════╗
║  INTERRUPTS & SIGNALS - COMPREHENSIVE TEST SUITE      ║
╚════════════════════════════════════════════════════════╝

=== SIGNAL SYSTEM TEST ===

1. Registering signal handlers...
   [OK] SIGINT handler registered
   [OK] SIGUSR1 handler registered

2. Raising SIGINT immediately...

[SIGNAL TEST] SIGINT (signal 2) received!
[SIGNAL TEST] This is a custom signal handler

3. Raising SIGUSR1 immediately...
[SIGNAL TEST] SIGUSR1 (signal 16) received!

4. Scheduling signals for deferred delivery...
   [OK] SIGINT scheduled
   [OK] SIGUSR1 scheduled
   Pending signals: 2

5. Dispatching pending signals...

[SIGNAL TEST] SIGINT (signal 2) received!
[SIGNAL TEST] This is a custom signal handler
[SIGNAL TEST] SIGUSR1 (signal 16) received!
   Pending signals after dispatch: 0

6. Unregistering handlers...
   [OK] SIGINT handler unregistered

7. Raising signal with no handler (should print warning)...
[SIGNAL] No handler registered for signal 2

=== SIGNAL SYSTEM TEST COMPLETE ===

[... autres tests ...]

╔════════════════════════════════════════════════════════╗
║  ALL TESTS COMPLETE                                    ║
╚════════════════════════════════════════════════════════╝
```

## Notes

- Les tests de signaux sont automatiques et non-destructifs
- Les tests I/O sont interactifs et nécessitent une saisie utilisateur
- Les tests de panic sont non-fatals (utilisent `save_registers()` et `save_stack_trace()` sans provoquer de halt)

## Voir aussi

- `/docs/interrupts_improvements.md` - Documentation complète des nouvelles fonctionnalités
- `/src/interrupt/signal.h` - API du système de signaux
- `/src/input/input.h` - API des fonctions d'entrée
- `/src/output/output.h` - API des fonctions de sortie
