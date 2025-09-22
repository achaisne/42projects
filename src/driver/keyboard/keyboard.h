#pragma once

#include "PS2.h"

void keyboard_init(void);
ps2_key_event_t keyboard_read_event(void);
