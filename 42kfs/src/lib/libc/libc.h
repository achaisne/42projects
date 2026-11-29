
#pragma once

#include <stdint.h>
#include <stddef.h>

/**
 * @brief Fill a memory area with a constant byte value
 * @param s Pointer to the memory area
 * @param c Value to set
 * @param n Number of bytes to set
 * @return Pointer to the memory area
 */
void *memset(void *s, int c, size_t n);

/**
 * @brief Copy memory area from src to dest
 * @param dest Destination pointer
 * @param src Source pointer
 * @param n Number of bytes to copy
 * @return Pointer to the destination
 */
void *memcpy(void *dest, const void *src, size_t n);

/**
 * @brief Move memory area from src to dest (handles overlap)
 * @param dest Destination pointer
 * @param src Source pointer
 * @param n Number of bytes to move
 * @return Pointer to the destination
 */
void *memmove(void *dest, const void *src, size_t n);

/**
 * @brief Compare two memory areas
 * @param s1 First memory area
 * @param s2 Second memory area
 * @param n Number of bytes to compare
 * @return 0 if equal, <0 if s1<s2, >0 if s1>s2
 */
int memcmp(const void *s1, const void *s2, size_t n);

/**
 * @brief Compare two strings
 * @param s1 First string
 * @param s2 Second string
 * @return 0 if equal, <0 if s1<s2, >0 if s1>s2
 */
int strcmp(const char *s1, const char *s2);

/**
 * @brief Compare two strings up to n characters
 * @param s1 First string
 * @param s2 Second string
 * @param n Maximum number of characters to compare
 * @return 0 if equal, <0 if s1<s2, >0 if s1>s2
 */
int strncmp(const char *s1, const char *s2, size_t n);

/**
 * @brief Get the length of a string (excluding null terminator)
 * @param s String pointer
 * @return Length of the string
 */
size_t strlen(const char *s);
