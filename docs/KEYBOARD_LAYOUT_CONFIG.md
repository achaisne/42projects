# Configuration du Layout Clavier

## Détection Automatique

Le kernel détecte automatiquement le layout clavier au démarrage en fonction de l'OS hôte :

- **macOS** : `LAYOUT_AZERTY_MAC` (par défaut)
- **Linux/Autres** : `LAYOUT_AZERTY` (par défaut)

Le layout détecté est affiché au démarrage :
```
[KEYBOARD] Auto-detected layout: AZERTY (Mac)
```

## Configuration Manuelle

### Au Moment de la Compilation

Pour forcer un layout spécifique, utilisez la variable `KEYBOARD_LAYOUT` :

```bash
# QWERTY
make KEYBOARD_LAYOUT=LAYOUT_QWERTY

# AZERTY PC
make KEYBOARD_LAYOUT=LAYOUT_AZERTY

# AZERTY Mac
make KEYBOARD_LAYOUT=LAYOUT_AZERTY_MAC
```

### Changer le Layout par Défaut

Modifiez le Makefile pour changer le comportement par défaut :

```makefile
# Dans Makefile, ligne ~30
KEYBOARD_LAYOUT ?= LAYOUT_QWERTY  # Force QWERTY par défaut
```

## Changer le Layout à l'Exécution

Vous pouvez toujours changer le layout manuellement avec la commande shell :

```
> layout qwerty
> layout azerty
> layout azerty-mac
```

## Layouts Disponibles

| Layout | Description | Utilisation |
|--------|-------------|-------------|
| `LAYOUT_QWERTY` | Clavier QWERTY standard | Anglophones, internationaux |
| `LAYOUT_AZERTY` | Clavier AZERTY PC | Francophones (PC) |
| `LAYOUT_AZERTY_MAC` | Clavier AZERTY Mac | Francophones (macOS) |

## Implémentation

### Fichiers Concernés

- `src/driver/keyboard/keyboard_config.h` - Configuration et déclarations
- `src/driver/keyboard/keyboard_config.c` - Détection automatique
- `src/driver/keyboard/keyboard.c` - Initialisation avec auto-détection
- `Makefile` - Configuration de compilation

### Logique de Détection

```c
// 1. Vérifie la macro de compilation DEFAULT_KEYBOARD_LAYOUT
// 2. Applique le layout détecté via ps2_set_layout()
// 3. Affiche un message informatif
```

### Variables de Compilation

- `DEFAULT_KEYBOARD_LAYOUT` : Définie par le Makefile selon l'OS hôte
- Peut être surchargée avec `make KEYBOARD_LAYOUT=...`

## Notes Techniques

- La détection se base sur l'OS **hôte** (celui qui compile), pas sur l'OS invité (VM)
- C'est un choix de conception car le kernel bare-metal n'a pas accès à l'environnement hôte
- Pour un usage en production, utilisez la configuration manuelle adaptée à votre environnement

---

*Configuration ajoutée le 12 novembre 2025*
