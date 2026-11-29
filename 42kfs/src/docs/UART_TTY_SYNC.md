# Synchronisation UART et TTY - Backspace

## Problème
La sortie TTY (écran VGA) et la sortie UART (port série) n'avaient pas le même comportement pour le caractère backspace (`\b`).

## Solution Implémentée

### 1. Gestion du backspace dans `printk` (`src/lib/printk.c`)

```c
static void print_char(uint8_t c)
{
    if (c == '\b')
    {
        // Erase character on both TTY and UART
        tty_backspace();
        // Send backspace sequence to UART: backspace, space, backspace
        uart_write_char('\b');
        uart_write_char(' ');
        uart_write_char('\b');
    }
    else
    {
        tty_putc(c);
        uart_write_char(c);
    }
}
```

### 2. Nouvelle fonction `output_backspace()` (`src/output/output.c`)

Ajout d'une API unifiée pour effacer un caractère sur tous les devices :

```c
/**
 * @brief Erase the last character on all output devices (backspace)
 */
void output_backspace(void)
{
    printk("\b");
}
```

### 3. Utilisation dans `input.c`

Le code d'entrée clavier utilise maintenant l'API unifiée :

```c
else if (kev.ascii == '\b' && len > 0)
{
    len--;
    buf[len] = '\0';
    output_backspace();  // Au lieu de tty_backspace() + uart_write_char()
}
```

## Comportement

### Sur TTY (écran VGA)
- `tty_backspace()` : recule le curseur et efface visuellement le caractère

### Sur UART (port série)
- Séquence envoyée : `\b` (0x08) + espace + `\b` (0x08)
- Effet : recule, écrit un espace, recule à nouveau
- Compatible avec la plupart des terminaux série (minicom, screen, etc.)

## Résultat

✅ **Les sorties TTY et UART sont maintenant synchronisées**
- Même comportement visuel sur l'écran VGA et le terminal série
- API unifiée pour gérer le backspace
- Compatible avec les terminaux standards

## Fichiers Modifiés

- `src/lib/printk.c` - Ajout gestion backspace dans `print_char()`
- `src/output/output.c` - Ajout fonction `output_backspace()`
- `src/output/output.h` - Déclaration `output_backspace()`
- `src/input/input.c` - Utilisation de `output_backspace()`

---

*Modification effectuée le 12 novembre 2025*
