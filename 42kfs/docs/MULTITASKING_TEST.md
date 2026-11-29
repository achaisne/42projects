# Implémentation du Test de Multitasking

## Résumé

Le test de multitasking a été ajouté pour valider le fonctionnement du scheduler round-robin et du context switching.

## Architecture

### Scheduler existant
Le scheduler était déjà implémenté dans `src/process/scheduler.c` avec :
- **Round-robin scheduling** : TIME_QUANTUM = 10 ticks
- **Frequency** : 100 Hz
- **Fonctions** : `scheduler_enable()`, `scheduler_disable()`, `scheduler_yield()`, `scheduler_block()`, `scheduler_unblock()`

### Nouveau test ajouté
Fichier : `src/test_tools/process/multitasking_test.c`

#### Tests implémentés :

1. **test_scheduler_yield()** : Teste la fonctionnalité yield du scheduler
   - Vérifie que le processus courant peut céder le CPU
   - Valide que le context switch fonctionne

2. **test_scheduler_block()** : Teste block/unblock
   - Crée un processus
   - Le bloque (state = PROCESS_BLOCKED)
   - Le débloque et vérifie qu'il passe à PROCESS_READY

3. **test_basic_multitasking()** : Test principal de multitasking
   - Crée 3 tâches concurrentes qui incrémentent des compteurs
   - Active le scheduler
   - Simule 50 timer ticks
   - Vérifie que toutes les tâches ont été exécutées
   - Prouve que le context switching fonctionne

## Utilisation

### Commande shell
```
42> test-multitasking
```

### Inclus dans test-all
Le test de multitasking est maintenant inclus dans la suite complète :
```
42> test-all
```

## Résultats attendus

Le test devrait afficher :
```
╔═══════════════════════════════════════════════════════════╗
║           Multitasking Test Suite                        ║
╚═══════════════════════════════════════════════════════════╝

=== Test: Scheduler Yield ===
  Current process: PID X
  Testing yield...
✓ Yield executed, current process: PID Y

=== Test: Scheduler Block/Unblock ===
✓ Created test process (PID: Z, state: 1)
  Blocked process (state: 3)
  Unblocked process (state: 1)
✓ Block/unblock works correctly

=== Test: Basic Multitasking ===
✓ Created 3 concurrent tasks (PIDs: A, B, C)
  Running tasks for 50 timer ticks...
  Task 1 counter: XXX
  Task 2 counter: YYY
  Task 3 counter: ZZZ
✓ All tasks executed (multitasking works!)

╔═══════════════════════════════════════════════════════════╗
║           All Multitasking Tests Passed ✓                ║
╚═══════════════════════════════════════════════════════════╝
```

## Notes techniques

### Task counters
Les tâches utilisent des compteurs volatiles pour éviter l'optimisation du compilateur :
```c
static volatile uint32_t task_counters[3] = {0, 0, 0};
```

### Simulation du temps
Le test simule 50 timer ticks pour laisser le temps aux tâches de s'exécuter :
```c
for (uint32_t i = 0; i < 50; i++)
{
    scheduler_tick();
    // Small delay to simulate real time
    for (volatile uint32_t j = 0; j < 10000; j++)
    {
        ;
    }
}
```

### Isolation des tests
- Le scheduler est activé au début de chaque test
- Le scheduler est désactivé à la fin de chaque test
- Cela évite les interférences entre tests

## Fichiers modifiés

1. **Nouveaux fichiers** :
   - `src/test_tools/process/multitasking_test.c`
   - `src/test_tools/process/multitasking_test.h`

2. **Fichiers modifiés** :
   - `src/test_tools/test_suite.h` : Ajout de l'include
   - `src/test_tools/test_suite.c` : Ajout du test dans test_all() et test_list_suites()
   - `src/test_tools/42sh/shell.c` : Ajout de la commande test-multitasking

## Prochaines étapes

Si le test fonctionne correctement, on pourra :
1. Tester avec des tâches plus complexes
2. Tester la priorité des processus (si implémentée)
3. Tester le preemptive scheduling avec des IRQ réelles
4. Mesurer les performances du context switching
