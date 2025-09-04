#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdbool.h>

#include "kernel.h"

char ps2_read_char();
int ps2_can_read();

#endif // KEYBOARD_H
