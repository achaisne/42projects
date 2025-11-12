# IPC (Inter-Process Communication) Helpers - Documentation

## Vue d'ensemble

Les **IPC helpers** sont des fonctions préparatoires pour la future implémentation de sockets dans le kernel. Ils permettent une communication bidirectionnelle entre processus via des **canaux de messages** (channels).

Cette implémentation respecte l'exigence KFS-5 :
> "Sockets communication helpers between processes"

---

## Architecture

### Structures de données

#### IPCChannel
```c
typedef struct IPCChannel {
    uint32_t channel_id;              // ID unique du canal
    IPCChannelState state;            // État (CLOSED, OPEN, BLOCKED)
    Process *owner;                   // Processus propriétaire
    Process *peer;                    // Processus connecté (optionnel)
    IPCMessage *message_queue_head;   // File de messages (tête)
    IPCMessage *message_queue_tail;   // File de messages (queue)
    uint32_t message_count;           // Nombre de messages en attente
} IPCChannel;
```

#### IPCMessage
```c
typedef struct IPCMessage {
    uint32_t sender_pid;              // PID de l'émetteur
    uint32_t receiver_pid;            // PID du récepteur
    uint32_t size;                    // Taille du message
    uint8_t data[IPC_BUFFER_SIZE];    // Données (256 octets max)
    struct IPCMessage *next;          // Message suivant (liste chaînée)
} IPCMessage;
```

---

## API des helpers

### Initialisation

#### `ipc_init()`
```c
void ipc_init(void);
```
Initialise le sous-système IPC. Appelé automatiquement par `process_init()`.

---

### Gestion des canaux

#### `ipc_create_channel()`
```c
int32_t ipc_create_channel(Process *process);
```
Crée un canal IPC pour un processus.

**Paramètres :**
- `process` : Processus propriétaire

**Retour :**
- ID du canal (≥ 0) en cas de succès
- -1 en cas d'erreur

**Exemple :**
```c
Process *p = process_current();
int32_t channel_id = ipc_create_channel(p);
if (channel_id >= 0) {
    printk("Canal créé : %d\n", channel_id);
}
```

---

#### `ipc_close_channel()`
```c
int32_t ipc_close_channel(Process *process, int32_t channel_id);
```
Ferme un canal IPC et libère les messages en attente.

**Paramètres :**
- `process` : Processus propriétaire
- `channel_id` : ID du canal à fermer

**Retour :**
- 0 en cas de succès
- -1 en cas d'erreur

---

### Communication

#### `ipc_connect()`
```c
int32_t ipc_connect(Process *source, int32_t source_channel, uint32_t target_pid);
```
Connecte deux processus via un canal IPC (préparation pour `connect()` socket).

**Paramètres :**
- `source` : Processus source
- `source_channel` : ID du canal source
- `target_pid` : PID du processus cible

**Retour :**
- 0 en cas de succès
- -1 si le processus cible n'existe pas

**Exemple :**
```c
// Processus A se connecte au processus B
int32_t channel = ipc_create_channel(process_a);
ipc_connect(process_a, channel, process_b->pid);
```

---

#### `ipc_send()`
```c
int32_t ipc_send(Process *sender, int32_t channel_id, const void *data, uint32_t size);
```
Envoie un message via un canal IPC (préparation pour `send()` socket).

**Paramètres :**
- `sender` : Processus émetteur
- `channel_id` : ID du canal
- `data` : Données à envoyer
- `size` : Taille des données (max 256 octets)

**Retour :**
- Nombre d'octets envoyés en cas de succès
- -1 en cas d'erreur

**Exemple :**
```c
const char *msg = "Hello!";
int32_t sent = ipc_send(current, channel, msg, strlen(msg) + 1);
if (sent > 0) {
    printk("Envoyé : %d octets\n", sent);
}
```

---

#### `ipc_recv()`
```c
int32_t ipc_recv(Process *receiver, int32_t channel_id, void *buffer, uint32_t size);
```
Reçoit un message depuis un canal IPC (préparation pour `recv()` socket).

**Paramètres :**
- `receiver` : Processus récepteur
- `channel_id` : ID du canal
- `buffer` : Buffer de réception
- `size` : Taille max du buffer

**Retour :**
- Nombre d'octets reçus (> 0)
- 0 si aucun message en attente
- -1 en cas d'erreur

**Exemple :**
```c
char buffer[256];
int32_t received = ipc_recv(current, channel, buffer, sizeof(buffer));
if (received > 0) {
    buffer[received] = '\0';
    printk("Reçu : %s\n", buffer);
} else if (received == 0) {
    printk("Aucun message\n");
}
```

---

### Utilitaires

#### `ipc_has_messages()`
```c
bool ipc_has_messages(Process *process, int32_t channel_id);
```
Vérifie si un canal a des messages en attente.

**Retour :** `true` si messages présents, `false` sinon

---

#### `ipc_message_count()`
```c
uint32_t ipc_message_count(Process *process, int32_t channel_id);
```
Retourne le nombre de messages en attente sur un canal.

**Retour :** Nombre de messages (0 si aucun)

---

## Exemple complet

```c
// Processus A : Émetteur
void process_a_main(void) {
    Process *self = process_current();
    
    // Créer un canal
    int32_t channel = ipc_create_channel(self);
    
    // Se connecter au processus B (PID 5)
    ipc_connect(self, channel, 5);
    
    // Envoyer un message
    const char *msg = "Hello from A!";
    ipc_send(self, channel, msg, strlen(msg) + 1);
    
    // Fermer le canal
    ipc_close_channel(self, channel);
}

// Processus B : Récepteur
void process_b_main(void) {
    Process *self = process_current();
    
    // Créer un canal
    int32_t channel = ipc_create_channel(self);
    
    // Attendre des messages (polling simple)
    while (true) {
        if (ipc_has_messages(self, channel)) {
            char buffer[256];
            int32_t received = ipc_recv(self, channel, buffer, sizeof(buffer));
            if (received > 0) {
                buffer[received] = '\0';
                printk("Message reçu : %s\n", buffer);
                break;
            }
        }
        scheduler_yield();
    }
    
    ipc_close_channel(self, channel);
}
```

---

## Tests disponibles

Suite de tests : `test_ipc()` dans `src/test_tools/process/ipc_test.c`

### Tests implémentés

1. **test_ipc_create_channel()** : Création de canal
2. **test_ipc_connect()** : Connexion entre processus
3. **test_ipc_send_recv()** : Envoi/réception de message
4. **test_ipc_multiple_messages()** : File de messages

**Commande shell :**
```bash
test-ipc
```

---

## Intégration avec les processus

### Champ ajouté dans `Process`
```c
typedef struct Process {
    // ... autres champs
    int32_t ipc_channels[8];  ///< IDs des canaux IPC (max 8 par processus)
    // ...
} Process;
```

### Initialisation
Dans `process_create()`, les canaux sont initialisés à -1 (aucun canal).

---

## Limitations actuelles

- **Max 32 canaux globaux** : `MAX_IPC_CHANNELS = 32`
- **Max 8 canaux par processus** : `Process.ipc_channels[8]`
- **Buffer fixe** : 256 octets par message (`IPC_BUFFER_SIZE`)
- **Pas de backpressure** : File illimitée (peut remplir la mémoire)
- **Pas de timeout** : `ipc_recv()` ne bloque pas

---

## Évolutions futures (pour sockets complets)

### Phase 1 : File descriptors
Intégrer les canaux IPC dans le système de file descriptors :
```c
int fd = socket(AF_INET, SOCK_STREAM, 0);  // Créer un canal IPC
```

### Phase 2 : Protocoles
Implémenter TCP/UDP sur les canaux IPC.

### Phase 3 : Réseau
Ajouter la stack réseau (IP, routage, ARP, etc.).

---

## Conformité KFS-5

✅ **V.1 Data** : "Sockets communication helpers between processes"
- `ipc_create_channel()` : Création de canal ✅
- `ipc_connect()` : Connexion entre processus ✅
- `ipc_send()` : Envoi de messages ✅
- `ipc_recv()` : Réception de messages ✅
- `ipc_close_channel()` : Fermeture de canal ✅

**Conclusion :** Les helpers IPC sont des **fondations solides** pour une future implémentation de sockets. Ils permettent déjà une communication inter-processus fonctionnelle et testée.
