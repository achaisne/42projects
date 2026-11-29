# Guide de Test - Multitâche Corrigé

## 🚀 Démarrage Rapide

### 1. Compiler
```bash
make
```

### 2. Lancer QEMU
```bash
make run
# ou
make debug
```

### 3. Dans le Kernel Shell
```bash
> test
```

## 📋 Ce que Vous Devez Observer

### Phase 1 : Tests Basiques (Scheduler OFF)
```
╔═══════════════════════════════════════════════════════════╗
║           Process Subsystem Test Suite                   ║
╚═══════════════════════════════════════════════════════════╝

>>> Running basic tests (scheduler disabled)...

=== Test: Process Creation ===
✓ Created process 1 (PID: 1)
✓ Created process 2 (PID: 2)

=== Test: Process Fork ===
...
```

Ces tests vérifient que les structures et fonctions de base fonctionnent.

### Phase 2 : Tests Multitâche (Scheduler ON) 🔥

```
╔═══════════════════════════════════════════════════════════╗
║           CRITICAL: Multitasking Demonstration           ║
╚═══════════════════════════════════════════════════════════╝

=== Test: Multitasking & Scheduling ===
This test proves that multiple processes execute concurrently
Watch for interleaved output from different processes

✓ Created 3 processes:
  - Process A (PID: 2)
  - Process B (PID: 3)
  - Process C (PID: 4)

>>> Enabling scheduler for multitasking...

>>> Letting processes run for a few seconds...

[PROC A] PID 2 started
[PROC A] PID 2 | iteration 0 | counter=1
[PROC B] PID 3 started
[PROC B] PID 3 | iteration 0 | counter=1
[PROC A] PID 2 | iteration 1 | counter=2
[PROC C] PID 4 started
[PROC C] PID 4 | iteration 0 | counter=1
[PROC B] PID 3 | iteration 1 | counter=2
[PROC A] PID 2 | iteration 2 | counter=3
...
```

### ✅ Preuves de Multitâche

#### 1. Output Entrecroisé
Les messages de différents processus (A, B, C) s'alternent :
- Prouve que le scheduler change de processus
- Montre l'exécution concurrente

#### 2. Compteurs Finaux
```
╔═══════════════════════════════════════════════════╗
║         MULTITASKING PROOF - Final Counters       ║
╠═══════════════════════════════════════════════════╣
║ Process A counter:         10                    ║
║ Process B counter:         10                    ║
║ Process C counter:         10                    ║
╚═══════════════════════════════════════════════════╝

✓ SUCCESS: All processes executed concurrently!
  The interleaved output proves multitasking is working.
```

Si tous les compteurs sont à 10, **le multitâche fonctionne** !

## 🔍 Que Vérifier

### ✅ Succès
- [ ] Output entrecroisé visible (messages A, B, C alternés)
- [ ] Tous les compteurs finaux = 10
- [ ] Message "SUCCESS: All processes executed concurrently!"
- [ ] Aucun crash ni panic

### ❌ Échec
Si vous voyez :
- Output d'un seul processus → Scheduler ne change pas de contexte
- Compteurs à 0 → Processus ne s'exécutent pas
- Kernel panic → Bug dans le changement de contexte

## 🛠️ Paramètres

### Timer
- Fréquence : **10 Hz** (100ms par tick)
- Configuré dans `kernel.c` : `timer_init(10)`

### Time Quantum
- Valeur : **10 ticks** = 1 seconde
- Défini dans `scheduler.h` : `#define TIME_QUANTUM 10`

### Processus de Test
Chaque processus :
- 10 itérations
- Busy wait de ~500000 itérations entre chaque
- Incrémente son compteur global
- Affiche son état avec [PROC X]

## 📊 Architecture du Test

```
test_processes()
  │
  ├─► Phase 1: Tests basiques (scheduler OFF)
  │     └─► process_create, fork, wait, signals, memory
  │
  └─► Phase 2: Tests multitâche (scheduler ON)
        ├─► test_multitasking()
        │     └─► 3 processus concurrents avec compteurs
        │
        └─► test_scheduling_order()
              └─► 2 processus pour vérifier round-robin
```

## 🎯 Objectif Final

Démontrer que :
1. ✅ Les processus sont créés correctement
2. ✅ Le scheduler les ordonnance (round-robin)
3. ✅ Le changement de contexte fonctionne
4. ✅ Plusieurs processus s'exécutent **vraiment** en multitâche
5. ✅ L'output prouve l'alternance entre processus

## 📝 Notes Techniques

### Changement de Contexte
- Sauvegarde : `process_switch_context()` (ASM)
- Premier lancement : `process_first_run()` (ASM)
- Fichier : `src/process/context_switch.s`

### Scheduler
- Type : **Round-robin simple**
- Préemption : Toutes les TIME_QUANTUM ticks
- Handler : `scheduler_tick()` appelé par timer IRQ

### Ready Queue
- Structure : FIFO
- Processus idle : **JAMAIS dans la queue**
- Ajout : `add_to_ready_queue()`
- Retrait : `remove_from_ready_queue()`

## ✅ Résultat Attendu

Vous devez voir :
```
✓ SUCCESS: All processes executed concurrently!
  The interleaved output proves multitasking is working.
```

Si c'est le cas : **Le multitâche fonctionne ! 🎉**
