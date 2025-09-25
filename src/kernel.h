/*
 * Central kernel header shim.
 * Route to the active architecture header so existing
 * #include "kernel.h" across the codebase keeps working.
 */
#pragma once

#define ALIGN_UP(x, align) (((x) + ((align) - 1)) & ~((align) - 1))

#include "x86.h"
#include "interrupts.h"
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Taille d'une page mémoire (4 Ko)
 */
#define PAGE_SIZE 4096

/**
 * @brief Adresse de début de l'espace kernel (ex: 0xC0000000)
 */
#define KERNEL_SPACE_START 0xC0000000

/**
 * @brief Adresse de fin de l'espace user (ex: 0xBFFFFFFF)
 */
#define USER_SPACE_END 0xBFFFFFFF

/**
 * @brief Nombre d'entrées dans une page directory/table
 */
#define PAGE_ENTRIES 1024

/**
 * @brief Flags pour les droits d'accès mémoire
 */
#define PAGE_PRESENT 0x1
#define PAGE_RW 0x2
#define PAGE_USER 0x4
#define PAGE_WRITE_THROUGH 0x8
#define PAGE_CACHE_DISABLE 0x10

/**
 * @brief Structure d'une entrée de page directory/table
 */
typedef struct PageEntry
{
    uint32_t value;
} PageEntry;

/**
 * @brief Structure d'un Page Directory
 */
typedef struct PageDirectory
{
    PageEntry entries[PAGE_ENTRIES];
} PageDirectory;

/**
 * @brief Structure d'un Page Table
 */
typedef struct PageTable
{
    PageEntry entries[PAGE_ENTRIES];
} PageTable;

/**
 * @brief Initialisation de la pagination
 */
void memory_init(void);

/**
 * @brief Alloue une page physique
 * @return Adresse physique de la page allouée
 */
uint32_t alloc_phys_page(void);

/**
 * @brief Libère une page physique
 * @param addr Adresse physique à libérer
 */
void free_phys_page(uint32_t addr);

/**
 * @brief Mappe une page virtuelle vers une page physique
 * @param virt_addr Adresse virtuelle
 * @param phys_addr Adresse physique
 * @param flags Flags d'accès
 */
void map_page(uint32_t virt_addr, uint32_t phys_addr, uint32_t flags);

/**
 * @brief Unmappe une page virtuelle
 * @param virt_addr Adresse virtuelle
 */
void unmap_page(uint32_t virt_addr);

/**
 * @brief Helpers physiques
 */
void *kmalloc(uint32_t size);
void kfree(void *ptr);
uint32_t ksize(void *ptr);
void *kbrk(uint32_t increment);

/**
 * @brief Helpers virtuels
 */
void *vmalloc(uint32_t size);
void vfree(void *ptr);
uint32_t vsize(void *ptr);
void *vbrk(uint32_t increment);

/**
 * @brief Kernel panic (fatal ou non)
 * @param msg Message d'erreur
 * @param fatal true = stop kernel, false = affiche seulement
 */
void kernel_panic(const char *msg, bool fatal);
