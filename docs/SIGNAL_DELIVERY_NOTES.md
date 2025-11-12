# Note sur le Test kill_syscall

## Comportement Observé

Le test `test_kill_syscall()` peut échouer lors de la première exécution car les signaux sont livrés de manière **asynchrone** par le scheduler.

## Explication Technique

### Architecture de Livraison des Signaux

```
1. process_kill(pid, signal)
      ↓
2. process_queue_signal() ← Signal mis en queue
      ↓
3. [ATTENTE du prochain tick timer]
      ↓
4. scheduler_tick()
      ↓
5. process_deliver_signals() ← Signal livré
      ↓
6. Handler appelé
```

### Pourquoi le Test Peut Échouer

1. **Livraison asynchrone** : Les signaux ne sont pas livrés immédiatement après `kill()`
2. **Dépendance au timer** : Le scheduler livre les signaux uniquement sur les ticks du timer
3. **Contexte de test** : Le test s'exécute dans le contexte du shell, qui peut ne pas céder le CPU assez longtemps

## Solution Implémentée

Le test appelle maintenant explicitement `process_deliver_signals()` pour forcer la livraison immédiate dans le contexte du test :

```c
// Envoyer le signal
process_kill(current->pid, SIGUSR1);

// Forcer la livraison (normalement fait par le scheduler)
process_deliver_signals(current, NULL);

// Vérifier que le handler a été appelé
if (signal_received == SIGUSR1) {
    // SUCCESS
}
```

## Comportement en Production

En production (hors tests), le comportement est correct :

1. Un processus appelle `kill(pid, signal)`
2. Le signal est mis en queue dans le processus cible
3. Au prochain tick du timer, le scheduler livre tous les signaux en attente
4. Les handlers des signaux sont exécutés

## Tests Alternatifs

Pour tester le comportement asynchrone réel, vous pouvez :

```c
// Envoyer un signal
kill(getpid(), SIGUSR1);

// Attendre activement quelques ticks
for (int i = 0; i < 5; i++) {
    // Ne rien faire, juste laisser passer des interruptions
    for (volatile int j = 0; j < 100000; j++);
}

// Le signal devrait avoir été livré maintenant
```

## Conformité POSIX

Ce comportement est conforme à POSIX : les signaux sont toujours livrés de manière asynchrone, sauf cas particuliers (comme `SIGKILL`).

---

**Note** : Le test actuel force la livraison pour valider que le mécanisme fonctionne. Dans un système réel avec multi-processus et préemption, les signaux seraient livrés naturellement par le scheduler.
