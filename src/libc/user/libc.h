
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Functions required by GCC
void *memset(void *s, int32_t c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);
int32_t memcmp(const void *s1, const void *s2, size_t n);

int32_t strcmp(const char *s1, const char *s2);
uint32_t strlen(const char *s);
bool is_in_char(char c, char *tab, size_t tab_size);