# Layouts de clavier supportés

## Vue d'ensemble

Le kernel supporte maintenant 3 layouts de clavier différents :

### 1. QWERTY (US) - `LAYOUT_QWERTY`
Layout standard américain.

**Touches principales :**
- Lettres : Q, W, E, R, T, Y, etc.
- Chiffres : 1, 2, 3, 4, 5, 6, 7, 8, 9, 0
- Symboles (sans Shift) : -, =, [, ], ;, ', `, \, ,, ., /
- Symboles (avec Shift) : !, @, #, $, %, ^, &, *, (, ), _, +, {, }, :, ", ~, |, <, >, ?

### 2. AZERTY PC (French) - `LAYOUT_AZERTY`
Layout AZERTY standard français pour clavier PC.

**Touches principales :**
- Lettres : A, Z, E, R, T, Y, etc.
- Chiffres (avec Shift) : &, é, ", ', (, §, è, !, ç, à, ), -
- Symboles : ^, $, m, ù, *, <
- Caractères spéciaux : é (e accent aigu), è (e accent grave), ç (c cédille), à (a accent grave), ù (u accent grave)

**Différences notables :**
- Les chiffres nécessitent Shift
- Position différente pour A, Z, W, Q, M
- Touche < en bas à gauche

### 3. AZERTY Mac (French MacBook) - `LAYOUT_AZERTY_MAC`
Layout AZERTY spécifique aux MacBook français.

**Touches principales :**
- Lettres : Identique à AZERTY PC (A, Z, E, R, T, Y, etc.)
- Chiffres (sans Shift) : &, é, ", ', (, §, !, ç, à, ), -
- Chiffres (avec Shift) : 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, °, _
- Symboles : ^, $, m, ù, `, <

**Différences avec AZERTY PC :**
- Le 7 produit ! (au lieu de è)
- Le 8 produit ç (au lieu de !)
- Le = produit - (au lieu de =)
- Le / produit = (au lieu de !)
- Touche ` au lieu de ² pour accent grave
- Touche # avec Shift+ù au lieu de %
- Touche > avec Shift+< 
- Symbole * avec Shift+$ au lieu de £

**Caractères Mac spécifiques :**
- Pas de caractère ² (remplacé par `)
- Position du @ différente
- Certains caractères accentués simplifiés

## Utilisation

### Changer de layout

```c
#include "driver/keyboard/PS2.h"

// Passer en AZERTY PC
ps2_set_layout(LAYOUT_AZERTY);

// Passer en AZERTY Mac
ps2_set_layout(LAYOUT_AZERTY_MAC);

// Passer en QWERTY
ps2_set_layout(LAYOUT_QWERTY);
```

### Récupérer le layout actuel

```c
keyboard_layout_t current = ps2_get_layout();

switch (current) {
    case LAYOUT_QWERTY:
        printk("QWERTY\n");
        break;
    case LAYOUT_AZERTY:
        printk("AZERTY PC\n");
        break;
    case LAYOUT_AZERTY_MAC:
        printk("AZERTY Mac\n");
        break;
}
```

## Exemple de commande shell

Vous pouvez créer une commande shell pour changer de layout :

```c
void shell_command_layout(const char *arg) {
    if (strcmp(arg, "azerty") == 0) {
        ps2_set_layout(LAYOUT_AZERTY);
        printk("Clavier AZERTY PC activé\n");
    } else if (strcmp(arg, "azerty-mac") == 0) {
        ps2_set_layout(LAYOUT_AZERTY_MAC);
        printk("Clavier AZERTY Mac activé\n");
    } else if (strcmp(arg, "qwerty") == 0) {
        ps2_set_layout(LAYOUT_QWERTY);
        printk("Clavier QWERTY activé\n");
    } else {
        printk("Usage: layout [qwerty|azerty|azerty-mac]\n");
    }
}
```

## Notes techniques

- Le layout est stocké globalement dans le driver PS/2
- Le changement de layout est instantané
- Aucun redémarrage n'est nécessaire
- Le layout par défaut est QWERTY au boot

## Tableaux de scancodes

Les fichiers suivants contiennent les mappings :
- `src/driver/keyboard/PS2.c` : Tables `scancode_ascii_*` et `scancode_shift_ascii_*`
- `src/driver/keyboard/PS2.h` : Enum `keyboard_layout_t`

Chaque layout possède 2 tables :
1. `scancode_ascii_*` : Caractères sans Shift
2. `scancode_shift_ascii_*` : Caractères avec Shift

Les tables sont indexées par le scancode brut reçu du clavier.
