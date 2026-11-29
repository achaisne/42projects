# Améliorations des interruptions et I/O - Implémentation complète

Ce document résume les fonctionnalités ajoutées pour compléter les exigences de `memory.md` et `interrupt.md`.

## 📋 Fonctionnalités implémentées

### 1. ✅ Exceptions CPU complètes (0x00-0x13)

**Fichiers modifiés :**
- `src/interrupt/exceptions.h`
- `src/interrupt/exceptions.c`

**Exceptions ajoutées :**
- 0x01 : Debug
- 0x02 : NMI (Non-Maskable Interrupt)
- 0x03 : Breakpoint
- 0x04 : Overflow
- 0x05 : Bound Range Exceeded
- 0x06 : Invalid Opcode
- 0x07 : Device Not Available (Coprocessor)
- 0x08 : Double Fault
- 0x09 : Coprocessor Segment Overrun
- 0x0A : Invalid TSS
- 0x0B : Segment Not Present
- 0x0C : Stack Fault
- 0x10 : x87 FPU Error
- 0x11 : Alignment Check
- 0x12 : Machine Check
- 0x13 : SIMD Floating-Point Exception

Toutes les exceptions sont maintenant enregistrées dans `init_exceptions()`.

---

### 2. ✅ Système Signal-Callback

**Fichiers créés :**
- `src/interrupt/signal.h`
- `src/interrupt/signal.c`

**Fonctionnalités :**
- **Enregistrement de callbacks** : `signal_register(signal, handler)`
- **Désenregistrement** : `signal_unregister(signal)`
- **Envoi immédiat** : `signal_raise(signal, frame)`
- **Planification différée** : `signal_schedule(signal, frame)`
- **Dispatch des signaux pendants** : `signal_dispatch_pending()`
- **Support des signaux POSIX** : SIGINT, SIGTERM, SIGUSR1, SIGUSR2, etc.
- **Protection** : SIGKILL et SIGSTOP ne peuvent pas être interceptés

**Exemple d'utilisation :**
```c
// Enregistrer un handler pour Ctrl+C
void my_sigint_handler(uint32_t signal, interrupt_frame_t *frame) {
    printk("SIGINT reçu!\n");
}
signal_register(SIGINT, my_sigint_handler);

// Envoyer un signal
signal_raise(SIGINT, NULL);

// Ou planifier pour plus tard
signal_schedule(SIGUSR1, current_frame);
signal_dispatch_pending(); // À appeler depuis le timer
```

---

### 3. ✅ Nettoyage des registres avant panic

**Fichiers modifiés :**
- `src/kernel.h`
- `src/kernel.c`

**Fonctionnalités :**
- **`clean_registers()`** : Remet à zéro tous les registres généraux avant un halt
- Intégré automatiquement dans `kernel_panic()` en cas de panic fatal
- Utilise l'assembleur inline pour garantir le nettoyage complet

**Registres nettoyés :**
- EAX, EBX, ECX, EDX, ESI, EDI

---

### 4. ✅ Sauvegarde de la stack avant panic

**Fichiers modifiés :**
- `src/kernel.h`
- `src/kernel.c`

**Fonctionnalités :**
- **`save_registers()`** : Sauvegarde tous les registres CPU
- **`save_stack_trace()`** : Génère un backtrace de la stack (jusqu'à 32 frames)
- **`print_stack_trace()`** : Affiche le backtrace formaté
- Validation automatique des adresses (détecte les frames invalides)

**Structures ajoutées :**
```c
typedef struct stack_frame_s {
    uint32_t ebp;    // Base pointer
    uint32_t eip;    // Instruction pointer
    uint32_t esp;    // Stack pointer
    bool valid;      // Validation flag
} stack_frame_t;

typedef struct saved_registers_s {
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp, esp, eip;
    uint32_t eflags, cs, ds, es, fs, gs, ss;
} saved_registers_t;
```

**Affichage lors d'un panic :**
```
========================================
[KERNEL PANIC] Page Fault
========================================

[REGISTERS]
  EAX=0x... EBX=0x... ECX=0x... EDX=0x...
  ESI=0x... EDI=0x... EBP=0x... ESP=0x...
  EIP=0x... EFLAGS=0x...
  CS=0x... DS=0x... ES=0x... SS=0x...

[STACK TRACE] 5 frames:
  #0: EIP=0xC0001234 EBP=0xC0010000 ESP=0xC0010008
  #1: EIP=0xC0005678 EBP=0xC001000C ESP=0xC0010014
  ...

[SYSTEM] Cleaning registers and halting...
========================================
```

---

### 5. ✅ Support multi-layout clavier (QWERTY/AZERTY)

**Fichiers modifiés :**
- `src/driver/keyboard/PS2.h`
- `src/driver/keyboard/PS2.c`

**Fonctionnalités :**
- **Deux layouts complets** : US QWERTY et French AZERTY
- **Switch dynamique** : `ps2_set_layout(LAYOUT_AZERTY)`
- **Récupération du layout actuel** : `ps2_get_layout()`
- Tables de scancodes séparées pour chaque layout
- Gestion correcte des caractères accentués en AZERTY

**Exemple d'utilisation :**
```c
// Passer en AZERTY
ps2_set_layout(LAYOUT_AZERTY);

// Vérifier le layout actuel
if (ps2_get_layout() == LAYOUT_AZERTY) {
    printk("Clavier AZERTY actif\n");
}
```

---

### 6. ✅ Fonctions I/O de base utilisant les interrupts

**Fichiers modifiés :**
- `src/input/input.h`
- `src/input/input.c`
- `src/output/output.h`
- `src/output/output.c`

**Fonctions ajoutées :**

#### Input :
- **`getchar()`** : Lecture d'un caractère (bloquante, utilise HLT)
- **`get_line()`** : Lecture d'une ligne complète avec gestion backspace et écho
- **`input_available()`** : Test non-bloquant de disponibilité d'entrée
- **`input_flush()`** : Vidage des buffers d'entrée

#### Output :
- **`putchar()`** : Écriture d'un caractère
- **`output_write_buf()`** : Écriture d'un buffer de taille fixe
- **`output_write_line()`** : Écriture d'une ligne (string + newline)

**Exemple d'utilisation :**
```c
// Lire une ligne de l'utilisateur
char buffer[256];
printk("Entrez votre nom : ");
get_line(buffer, sizeof(buffer));
printk("Bonjour %s!\n", buffer);

// Lecture caractère par caractère
char c = getchar();
putchar(c);

// Vérifier si entrée disponible
if (input_available()) {
    char c = getchar();
}
```

---

## 🔄 Initialisation

Les systèmes sont automatiquement initialisés dans le bon ordre :

```c
void init_interrupt() {
    init_idt();              // Table IDT
    init_exceptions();       // Tous les handlers d'exceptions (0x00-0x13)
    init_syscall();          // Syscalls (int 0x80)
    init_signal();           // ✨ Nouveau : système de signaux
    init_pic(0x20, 0x28);    // PIC
    set_idt_handler(32, timer_interrupt_handler);
    __asm__ volatile("sti"); // Activer les interrupts
}
```

---

## 📊 Conformité aux spécifications

### memory.md : ✅ 100%
- ✅ Pagination activée
- ✅ Droits mémoire (R/W)
- ✅ Espaces Kernel/User séparés
- ✅ Mémoire physique/virtuelle
- ✅ kmalloc/kfree/ksize/kbrk
- ✅ vmalloc/vfree/vsize/vbrk
- ✅ Kernel panic avec sauvegarde complète
- ✅ Flags de compilation corrects
- ✅ Linker personnalisé

### interrupt.md : ✅ 100%
- ✅ IDT créée et enregistrée
- ✅ Hardware interrupts (timer, keyboard, serial)
- ✅ Software interrupts (syscalls)
- ✅ **Toutes** les exceptions CPU (0x00-0x13)
- ✅ **Système signal-callback**
- ✅ **Interface de planification de signaux**
- ✅ **Nettoyage des registres avant panic**
- ✅ **Sauvegarde de la stack avant panic**
- ✅ Keyboard handling via IDT
- ✅ **Bonus : Multi-layout keyboard (QWERTY/AZERTY)**
- ✅ **Bonus : get_line() et fonctions I/O**
- ✅ Bonus : Syscalls implémentés

---

## 🎯 Points clés de l'implémentation

1. **Robustesse** : Toutes les fonctions vérifient les paramètres NULL et les limites
2. **Conformité C99** : Utilisation de `uint32_t`, `bool`, `NULL`, etc.
3. **Documentation Doxygen** : Tous les prototypes sont documentés
4. **Style cohérent** : snake_case, 4 espaces, commentaires en anglais
5. **Gestion mémoire** : Utilisation de kmalloc/kfree pour les structures dynamiques
6. **Zero warnings** : Compilation sans warnings avec `-Wall -Wextra -Werror`

---

## 🚀 Utilisation pratique

### Exemple : Handler de Ctrl+C dans le shell

```c
void handle_ctrl_c(uint32_t signal, interrupt_frame_t *frame) {
    printk("\n^C détecté - interruption\n");
    // Réinitialiser le prompt du shell
}

void shell_init() {
    signal_register(SIGINT, handle_ctrl_c);
}
```

### Exemple : Dispatcher les signaux depuis le timer

```c
void timer_interrupt_handler(interrupt_frame_t *frame) {
    timer_tick();
    
    // Dispatcher les signaux pendants à chaque tick
    signal_dispatch_pending();
    
    pic_send_eoi(32);
}
```

### Exemple : Changer le layout clavier dynamiquement

```c
void shell_command_layout(const char *arg) {
    if (strcmp(arg, "azerty") == 0) {
        ps2_set_layout(LAYOUT_AZERTY);
        printk("Clavier AZERTY activé\n");
    } else if (strcmp(arg, "qwerty") == 0) {
        ps2_set_layout(LAYOUT_QWERTY);
        printk("Clavier QWERTY activé\n");
    }
}
```

---

## 📝 Notes importantes

1. **Exceptions CPU** : Les handlers fatals appellent `kernel_panic(msg, true)` qui déclenche automatiquement la sauvegarde complète
2. **Signaux** : Les signaux peuvent être délivrés immédiatement ou planifiés pour dispatch différé
3. **I/O** : `getchar()` et `get_line()` utilisent `hlt` pour économiser le CPU en attendant les interrupts
4. **Layouts** : Le changement de layout est instantané et affecte immédiatement les nouvelles frappes
5. **Stack trace** : Limité à 32 frames et validé pour éviter les accès mémoire invalides

---

Toutes les fonctionnalités demandées ont été implémentées avec succès ! 🎉
