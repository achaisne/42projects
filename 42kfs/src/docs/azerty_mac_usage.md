# Exemple d'utilisation du layout AZERTY Mac

## Test rapide

Pour tester le nouveau layout AZERTY Mac dans votre kernel :

```c
#include "driver/keyboard/PS2.h"
#include "printk.h"

void test_azerty_mac(void)
{
    printk("=== Test du layout AZERTY Mac ===\n\n");
    
    // Activer le layout AZERTY Mac
    ps2_set_layout(LAYOUT_AZERTY_MAC);
    
    printk("Layout AZERTY Mac activé !\n");
    printk("Tapez quelques caractères pour tester...\n\n");
    
    printk("Différences principales avec AZERTY PC :\n");
    printk("  - Chiffre 7 : ! (au lieu de è)\n");
    printk("  - Chiffre 8 : ç (au lieu de !)\n");
    printk("  - Touche = : - (au lieu de =)\n");
    printk("  - Touche / : = (au lieu de !)\n");
    printk("  - Shift+ù : # (au lieu de %%)\n");
    printk("  - Shift+$ : * (au lieu de £)\n\n");
    
    printk("Testez en tapant : &é\"'(§!çà)-_\n");
}
```

## Intégration dans le shell

Si vous avez un shell, ajoutez une commande pour changer de layout :

```c
// Dans votre fichier shell.c

void shell_handle_layout_command(const char *args)
{
    if (args == NULL || *args == '\0')
    {
        // Afficher le layout actuel
        keyboard_layout_t current = ps2_get_layout();
        printk("Layout actuel : ");
        switch (current)
        {
            case LAYOUT_QWERTY:
                printk("QWERTY (US)\n");
                break;
            case LAYOUT_AZERTY:
                printk("AZERTY (PC)\n");
                break;
            case LAYOUT_AZERTY_MAC:
                printk("AZERTY (MacBook)\n");
                break;
            default:
                printk("Inconnu\n");
                break;
        }
        printk("Usage: layout [qwerty|azerty|mac]\n");
        return;
    }
    
    // Changer le layout
    if (strcmp(args, "qwerty") == 0)
    {
        ps2_set_layout(LAYOUT_QWERTY);
        printk("✓ Layout QWERTY activé\n");
    }
    else if (strcmp(args, "azerty") == 0)
    {
        ps2_set_layout(LAYOUT_AZERTY);
        printk("✓ Layout AZERTY PC activé\n");
    }
    else if (strcmp(args, "mac") == 0 || strcmp(args, "azerty-mac") == 0)
    {
        ps2_set_layout(LAYOUT_AZERTY_MAC);
        printk("✓ Layout AZERTY Mac activé\n");
    }
    else
    {
        printk("✗ Layout inconnu : %s\n", args);
        printk("Layouts disponibles : qwerty, azerty, mac\n");
    }
}

// Dans votre boucle principale du shell
if (strcmp(cmd, "layout") == 0)
{
    shell_handle_layout_command(args);
}
```

## Utilisation en ligne de commande

```bash
# Afficher le layout actuel
> layout

# Changer pour QWERTY
> layout qwerty

# Changer pour AZERTY PC
> layout azerty

# Changer pour AZERTY Mac
> layout mac
```

## Tableau de correspondance

| Touche | AZERTY PC | AZERTY Mac | Différence |
|--------|-----------|------------|------------|
| 7      | è         | !          | ✓          |
| 8      | !         | ç          | ✓          |
| =      | =         | -          | ✓          |
| /      | !         | =          | ✓          |
| Shift+ù| %         | #          | ✓          |
| Shift+$| £         | *          | ✓          |
| `~     | ²         | `          | ✓          |

## Caractères spéciaux sur MacBook AZERTY

**Sans Shift :**
- Ligne des chiffres : `& é " ' ( § ! ç à ) - _`
- Ligne AZERTY : `a z e r t y u i o p ^ $`
- Ligne QSDFG : `q s d f g h j k l m ù ``
- Ligne WXCVB : `< w x c v b n , ; : =`

**Avec Shift :**
- Ligne des chiffres : `1 2 3 4 5 6 7 8 9 0 ° _`
- Ligne AZERTY : `A Z E R T Y U I O P ¨ *`
- Ligne QSDFG : `Q S D F G H J K L M % #`
- Ligne WXCVB : `> W X C V B N ? . / +`

## Tests à effectuer

Pour valider le bon fonctionnement du layout AZERTY Mac :

1. **Test des chiffres sans Shift** : &é"'(§!çà)-
2. **Test des chiffres avec Shift** : 1234567890°
3. **Test des lettres** : azerty / AZERTY
4. **Test des caractères spéciaux** : ^$ù`<
5. **Test avec Shift** : ¨*%#>

Tous ces caractères doivent s'afficher correctement selon la position des touches sur un MacBook AZERTY français.

## Notes

- Le layout est global et affecte immédiatement toutes les entrées clavier
- Aucun redémarrage n'est nécessaire
- Le layout par défaut au boot est QWERTY
- Le changement de layout peut être effectué à tout moment
