# Context Switching - TODO Implementation

## État actuel

Le sous-système de processus est implémenté avec les fonctionnalités suivantes :
- ✅ Création de processus (`process_create`)
- ✅ Fork (`process_fork`)
- ✅ Wait/reap zombies (`process_wait`)
- ✅ Gestion des signaux (`process_queue_signal`, `process_deliver_signals`)
- ✅ Memory management (heap, stack, page directory par processus)
- ✅ Scheduler round-robin (`scheduler_tick`, `scheduler_yield`)
- ✅ États de processus (READY, RUNNING, BLOCKED, ZOMBIE)

**MAIS** : Le changement de contexte réel (context switching) n'est **pas implémenté**.

## Pourquoi ça ne crash pas dans les tests ?

Les tests actuels fonctionnent car :
1. Les processus sont créés mais jamais réellement exécutés
2. `process_schedule()` met à jour `current_process` mais ne saute pas vers le nouveau code
3. Les tests appellent directement les fonctions au lieu de laisser le scheduler les exécuter
4. Aucun vrai changement de contexte CPU n'est tenté

## Ce qui manque pour le vrai multitasking

### 1. Sauvegarde du contexte lors des interruptions

**Fichier** : `src/interrupt/trapasm.s` ou `src/interrupt/handlers.c`

Lors d'une interruption (timer, syscall, etc.), il faut sauvegarder **tous** les registres du processus actuel dans sa structure `ProcessContext` :

```c
typedef struct ProcessContext
{
    uint32_t eip;    // Instruction pointer
    uint32_t esp;    // Stack pointer
    uint32_t ebp;    // Base pointer
    uint32_t eax;    // General purpose registers
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
    uint32_t esi;
    uint32_t edi;
    uint32_t eflags; // Flags register
    uint32_t cr3;    // Page directory base register
} ProcessContext;
```

**Code assembleur nécessaire** :
```asm
; Dans l'handler d'interruption
pusha           ; Sauvegarde EAX, EBX, ECX, EDX, ESI, EDI, EBP, ESP
pushf           ; Sauvegarde EFLAGS

; Appel C pour sauvegarder dans current_process->context
call save_context

; Après le scheduling
call load_context

popf            ; Restaure EFLAGS
popa            ; Restaure tous les registres
iret            ; Retour d'interruption
```

### 2. Implémentation de `process_switch()`

**Fichier** : `src/process/context_switch.s` (à créer)

Cette fonction doit :
1. Sauvegarder le contexte complet du processus actuel
2. Charger le contexte du nouveau processus
3. Changer de page directory (CR3)
4. Changer de stack (ESP)
5. Sauter au nouveau EIP

**Exemple de code assembleur** :
```asm
.global process_switch_asm
process_switch_asm:
    ; Arguments: prev (8(%ebp)), next (12(%ebp))
    push %ebp
    mov %esp, %ebp
    
    ; Sauvegarder contexte du processus actuel
    mov 8(%ebp), %eax       ; prev
    test %eax, %eax
    jz switch_to_next
    
    ; Sauvegarder registres dans prev->context
    mov %ebx, 12(%eax)      ; context.ebx
    mov %ecx, 16(%eax)      ; context.ecx
    mov %edx, 20(%eax)      ; context.edx
    mov %esi, 24(%eax)      ; context.esi
    mov %edi, 28(%eax)      ; context.edi
    mov %ebp, 8(%eax)       ; context.ebp
    mov %esp, 4(%eax)       ; context.esp
    pushf
    pop %ebx
    mov %ebx, 32(%eax)      ; context.eflags
    
switch_to_next:
    ; Charger contexte du nouveau processus
    mov 12(%ebp), %eax      ; next
    
    ; Charger CR3 (page directory)
    mov 36(%eax), %ebx      ; context.cr3
    mov %ebx, %cr3
    
    ; Charger registres depuis next->context
    mov 12(%eax), %ebx      ; context.ebx
    mov 16(%eax), %ecx      ; context.ecx
    mov 20(%eax), %edx      ; context.edx
    mov 24(%eax), %esi      ; context.esi
    mov 28(%eax), %edi      ; context.edi
    mov 8(%eax), %ebp       ; context.ebp
    mov 4(%eax), %esp       ; context.esp
    
    ; Charger EFLAGS
    mov 32(%eax), %ebx
    push %ebx
    popf
    
    ; Sauter au nouveau EIP
    mov 0(%eax), %ebx       ; context.eip
    jmp *%ebx
```

### 3. Initialisation correcte du contexte dans `process_create()`

**Fichier** : `src/process/process.c`

Actuellement, le contexte est initialisé mais jamais utilisé. Il faut :

1. **Préparer la stack** avec une adresse de retour valide
2. **Initialiser EIP** pour pointer vers la fonction d'entrée
3. **Initialiser ESP** pour pointer vers le sommet de la stack
4. **Initialiser EFLAGS** avec les interruptions activées (bit 9 = IF)

```c
// Dans process_create()
process->context.eip = (uint32_t)entry_point;
process->context.esp = process->memory.stack_start + process->memory.stack_size - 4;
process->context.ebp = process->context.esp;
process->context.eflags = 0x202;  // IF (interrupts) + reserved bit 1
process->context.cr3 = (uint32_t)process->memory.page_dir;

// Préparer la stack avec une fonction de sortie
uint32_t *stack = (uint32_t *)process->context.esp;
stack[0] = (uint32_t)process_exit_wrapper;  // Adresse de retour si la fonction retourne
```

### 4. Wrapper de sortie pour les processus

**Fichier** : `src/process/process.c`

Créer une fonction qui sera appelée si un processus retourne de sa fonction principale :

```c
void process_exit_wrapper(void)
{
    Process *current = process_current();
    if (current != NULL)
    {
        process_exit(current, 0);
    }
    while (1)
    {
        __asm__ volatile("hlt");
    }
}
```

### 5. Intégration avec le timer

**Fichier** : `src/interrupt/timer.c`

Le timer doit appeler `scheduler_tick()` à chaque tick :

```c
void timer_handler(interrupt_frame_t *frame)
{
    ticks++;
    
    // Appeler le scheduler
    scheduler_tick();
    
    // EOI au PIC
    pic_send_eoi(0);
}
```

## Tests à effectuer après implémentation

1. **Test simple** : Créer 2 processus qui affichent leur PID en boucle
2. **Test yield** : Vérifier que `scheduler_yield()` change bien de processus
3. **Test timer** : Laisser le timer préempter automatiquement les processus
4. **Test fork** : Forker un processus et vérifier que parent et enfant s'exécutent

## Difficultés attendues

1. **Corruption de stack** : Si ESP n'est pas correctement sauvegardé/restauré
2. **Page fault** : Si CR3 pointe vers un mauvais page directory
3. **Triple fault** : Si le contexte est corrompu (reboot immédiat)
4. **Race conditions** : Si les interruptions ne sont pas correctement gérées

## Ordre d'implémentation recommandé

1. ✅ Structures de données (ProcessContext) - **FAIT**
2. ✅ Gestion basique des processus - **FAIT**
3. ⚠️  Sauvegarde du contexte dans les interruptions - **À FAIRE**
4. ⚠️  `process_switch()` en assembleur - **À FAIRE**
5. ⚠️  Initialisation correcte de la stack - **À FAIRE**
6. ⚠️  Tests progressifs - **À FAIRE**

## Références

- [OSDev Wiki - Context Switching](https://wiki.osdev.org/Context_Switching)
- [JamesM's Kernel Tutorial - Multitasking](http://www.jamesmolloy.co.uk/tutorial_html/9.-Multitasking.html)
- Intel 386 Manual - Task Switching

## Note importante

Sans changement de contexte, les tests actuels fonctionnent car :
- Les processus ne tournent jamais vraiment
- `current_process` est juste un pointeur qui change
- Aucun saut vers du code utilisateur n'est tenté

C'est suffisant pour tester la **gestion** des processus, mais pas pour le **vrai multitasking**.
