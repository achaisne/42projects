#include "libc.h"

void *memset(void *s, int c, size_t n)
{
    unsigned char *p = (unsigned char *)s;
    size_t i = 0;
    unsigned long cc;
    size_t wsize = sizeof(unsigned long);

    if (wsize > 1 && n >= wsize)
    {
        cc = (unsigned char)c;
        cc |= cc << 8;
        cc |= cc << 16;

        while (((uintptr_t)p % wsize) && n)
        {
            *p++ = (unsigned char)c;
            n--;
        }
        unsigned long *wp = (unsigned long *)p;
        size_t wn = n / wsize;
        for (i = 0; i < wn; i++)
            wp[i] = cc;
        p = (unsigned char *)(wp + wn);
        n -= wn * wsize;
    }
    while (n--)
        *p++ = (unsigned char)c;
    return s;
}

void *memcpy(void *dest, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    size_t wsize = sizeof(unsigned long);
    size_t i = 0;

    if (wsize > 1 && n >= wsize && ((uintptr_t)d % wsize) == 0 && ((uintptr_t)s % wsize) == 0)
    {
        unsigned long *wd = (unsigned long *)d;
        const unsigned long *ws = (const unsigned long *)s;
        size_t wn = n / wsize;
        for (i = 0; i < wn; i++)
            wd[i] = ws[i];
        d = (unsigned char *)(wd + wn);
        s = (const unsigned char *)(ws + wn);
        n -= wn * wsize;
    }
    while (n--)
        *d++ = *s++;
    return dest;
}

void *memmove(void *dest, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dest;
    const unsigned char *s = (const unsigned char *)src;
    size_t wsize = sizeof(unsigned long);
    size_t i;

    if (d < s)
    {
        if (wsize > 1 && n >= wsize && ((uintptr_t)d % wsize) == 0 && ((uintptr_t)s % wsize) == 0)
        {
            unsigned long *wd = (unsigned long *)d;
            const unsigned long *ws = (const unsigned long *)s;
            size_t wn = n / wsize;
            for (i = 0; i < wn; i++)
                wd[i] = ws[i];
            d = (unsigned char *)(wd + wn);
            s = (const unsigned char *)(ws + wn);
            n -= wn * wsize;
        }
        while (n--)
            *d++ = *s++;
    }
    else if (d > s)
    {
        d += n;
        s += n;
        if (wsize > 1 && n >= wsize && ((uintptr_t)d % wsize) == 0 && ((uintptr_t)s % wsize) == 0)
        {
            unsigned long *wd = (unsigned long *)d;
            const unsigned long *ws = (const unsigned long *)s;
            size_t wn = n / wsize;
            for (i = 0; i < wn; i++)
                wd[-(i + 1)] = ws[-(i + 1)];
            d -= wn * wsize;
            s -= wn * wsize;
            n -= wn * wsize;
        }
        while (n--)
            *(--d) = *(--s);
    }
    return dest;
}

int memcmp(const void *s1, const void *s2, size_t n)
{
    const unsigned char *p1 = (const unsigned char *)s1;
    const unsigned char *p2 = (const unsigned char *)s2;
    size_t wsize = sizeof(unsigned long);
    size_t i;

    if (wsize > 1 && n >= wsize && ((uintptr_t)p1 % wsize) == 0 && ((uintptr_t)p2 % wsize) == 0)
    {
        const unsigned long *w1 = (const unsigned long *)p1;
        const unsigned long *w2 = (const unsigned long *)p2;
        size_t wn = n / wsize;
        for (i = 0; i < wn; i++)
        {
            if (w1[i] != w2[i])
            {
                const unsigned char *b1 = (const unsigned char *)&w1[i];
                const unsigned char *b2 = (const unsigned char *)&w2[i];
                size_t j;
                for (j = 0; j < wsize; j++)
                {
                    if (b1[j] != b2[j])
                        return b1[j] - b2[j];
                }
            }
        }
        p1 = (const unsigned char *)(w1 + wn);
        p2 = (const unsigned char *)(w2 + wn);
        n -= wn * wsize;
    }
    while (n--)
    {
        if (*p1 != *p2)
            return *p1 - *p2;
        p1++;
        p2++;
    }
    return 0;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && (*s1 == *s2))
    {
        s1++;
        s2++;
    }
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    if (n == 0)
    {
        return 0;
    }

    while (n > 0 && *s1 && (*s1 == *s2))
    {
        s1++;
        s2++;
        n--;
    }

    if (n == 0)
    {
        return 0;
    }

    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

size_t strlen(const char *s)
{
    size_t len = 0;
    while (s[len])
    {
        len++;
    }
    return len;
}