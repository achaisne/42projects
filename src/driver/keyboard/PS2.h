
#pragma once

#include <stdbool.h>

#include "kernel.h"

// Structure de retour d'un événement clavier
typedef struct
{
    char ascii;             // Caractère ASCII (0 si touche spéciale)
    unsigned char mods;     // Modificateurs : bit 0=Shift, 1=Ctrl, 2=Alt, 3=CapsLock
    unsigned char special;  // Code touche spéciale (F1-F12, etc.), 0 sinon
    unsigned char scancode; // Scancode brut
} ps2_key_event_t;

void ps2_init(void);
ps2_key_event_t ps2_read_event(void);
int ps2_can_read(void);
void ps2_interrupt_handler(interrupt_frame_t *frame);
