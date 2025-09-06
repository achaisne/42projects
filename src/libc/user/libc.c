#include "libc.h"

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && (*s1 == *s2))
    {
        s1++;
        s2++;
    }
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

unsigned int strlen(const char *s)
{
    unsigned int len = 0;
    while (s[len])
        len++;
    return len;
}
bool is_in_char(char c, char *tab, size_t tab_size)
{
    for (size_t i = 0; i < tab_size; i++)
    {
        if (c == tab[i])
            return (true);
    }
    return (false);
}