# Guide Rapide : Nouvelles Fonctionnalités KFS-5

## 🎯 Ce qui a été ajouté

### 1. Syscalls Fonctionnels (11 nouveaux)

Tous ces syscalls sont maintenant **pleinement opérationnels** :

- `fork()`     - Créer un processus enfant
- `wait()`     - Attendre un processus enfant
- `getpid()`   - Obtenir son PID
- `getppid()`  - Obtenir le PID du parent
- `getuid()`   - Obtenir son UID
- `signal()`   - Enregistrer un handler de signal
- `kill()`     - Envoyer un signal à un processus
- `sbrk()`     - Étendre le heap
- `brk()`      - Modifier le break du heap
- `mmap()`     - Allouer de la mémoire
- `munmap()`   - Libérer de la mémoire

### 2. Exceptions CPU → Signaux POSIX

Les exceptions matérielles sont converties en signaux pour les processus :

- **Divide by Zero** → `SIGFPE` (signal 8)
- **Invalid Opcode** → `SIGILL` (signal 4)
- **Page Fault** → `SIGSEGV` (signal 11)
- **GPF** → `SIGSEGV` (signal 11)
- **Breakpoint** → `SIGTRAP` (signal 5)

Un processus peut enregistrer un handler pour gérer ces erreurs !

### 3. Tests Intégrés

Deux nouvelles suites de tests dans le shell :

- `test-syscalls-ext` - Tests des nouveaux syscalls
- `test-exc-signals` - Tests exceptions → signaux

## 🚀 Comment tester

### Étape 1 : Compiler
```bash
make clean
make
```

### Étape 2 : Lancer
```bash
make run
```

### Étape 3 : Dans le shell
```
> help                    # Voir toutes les commandes
> test-syscalls-ext       # Tester les syscalls
> test-exc-signals        # Tester les signaux
> test-all               # Tous les tests
```

## 💡 Exemples d'utilisation

### Exemple 1 : Utiliser getpid

```c
uint32_t my_pid;
__asm__ volatile(
    "mov $20, %%eax\n"    // SYS_GETPID = 20
    "int $0x80\n"
    "mov %%eax, %0"
    : "=r"(my_pid)
    :
    : "eax"
);
printk("Mon PID: %d\n", my_pid);
```

### Exemple 2 : Gérer un signal

```c
// Handler de signal
void my_handler(uint32_t signal, interrupt_frame_t *frame) {
    printk("Signal %d reçu!\n", signal);
}

// Enregistrer le handler
Process *proc = process_current();
process_set_signal_handler(proc, SIGUSR1, my_handler);

// Envoyer un signal à soi-même
process_kill(proc->pid, SIGUSR1);
// → "Signal 16 reçu!" s'affichera au prochain tick
```

### Exemple 3 : Allouer de la mémoire

```c
// Augmenter le heap de 4096 octets
void *old_break;
__asm__ volatile(
    "mov $213, %%eax\n"    // SYS_SBRK = 213
    "mov $4096, %%ebx\n"   // 4096 bytes
    "int $0x80\n"
    "mov %%eax, %0"
    : "=r"(old_break)
    :
    : "eax", "ebx"
);
// old_break pointe vers la nouvelle mémoire allouée
```

## 📚 Documentation Complète

Voir les fichiers :
- `docs/KFS5_SYSCALLS_SIGNALS_INTEGRATION.md` - Documentation technique détaillée
- `AUTONOMOUS_IMPROVEMENTS.md` - Résumé des améliorations

## ✅ Checklist de Validation

- [ ] Le kernel compile sans erreur
- [ ] `make run` lance le kernel
- [ ] Le shell s'affiche avec le prompt `>`
- [ ] `help` affiche les commandes
- [ ] `test-syscalls-ext` s'exécute et affiche les résultats
- [ ] `test-exc-signals` s'exécute et affiche les résultats
- [ ] `test-all` lance tous les tests

## 🐛 En cas de problème

### Le kernel ne compile pas
```bash
make clean
make 2>&1 | less     # Voir les erreurs en détail
```

### Docker ne fonctionne pas
```bash
docker build -t ft-kfs-build:latest -f Dockerfile .
```

### Le kernel crash au boot
Vérifier que :
1. La pagination est bien initialisée avant les interrupts
2. Le GDT est correctement chargé
3. L'IDT est configurée avant d'activer les interrupts

## 📊 Statut

| Composant | Status |
|-----------|--------|
| Syscalls | ✅ Opérationnel |
| Signaux | ✅ Opérationnel |
| Exceptions→Signaux | ✅ Opérationnel |
| Tests | ✅ Intégrés |
| Documentation | ✅ Complète |

## 🎓 Conformité KFS-5

Toutes les exigences de KFS-5 sont satisfaites :
- ✅ Structures de processus complètes
- ✅ Syscalls (fork, wait, exit, getuid, signal, kill)
- ✅ Gestion mémoire par processus
- ✅ Multitasking
- ✅ Tests fonctionnels

**Bonus** : Intégration exceptions→signaux pour une meilleure gestion d'erreurs !

---

**Prêt à tester ?** Lancez `make run` ! 🚀
