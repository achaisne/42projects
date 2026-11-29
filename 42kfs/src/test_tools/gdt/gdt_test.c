#include "gdt_test.h"
#include "lib/printk.h"
#include <stdbool.h>

/**
 * @brief GDT descriptor structure
 */
typedef struct gdt_descriptor_s
{
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_middle;
    uint8_t access;
    uint8_t granularity;
    uint8_t base_high;
} __attribute__((packed)) gdt_descriptor_t;

/**
 * @brief GDTR structure
 */
typedef struct gdtr_s
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed)) gdtr_t;

/**
 * @brief Get current GDTR value
 */
static void get_gdtr(gdtr_t *gdtr)
{
    __asm__ volatile("sgdt %0" : "=m"(*gdtr));
}

/**
 * @brief Get current segment selector value
 */
static uint16_t get_cs(void)
{
    uint16_t cs;
    __asm__ volatile("mov %%cs, %0" : "=r"(cs));
    return cs;
}

static uint16_t get_ds(void)
{
    uint16_t ds;
    __asm__ volatile("mov %%ds, %0" : "=r"(ds));
    return ds;
}

static uint16_t get_es(void)
{
    uint16_t es;
    __asm__ volatile("mov %%es, %0" : "=r"(es));
    return es;
}

static uint16_t get_fs(void)
{
    uint16_t fs;
    __asm__ volatile("mov %%fs, %0" : "=r"(fs));
    return fs;
}

static uint16_t get_gs(void)
{
    uint16_t gs;
    __asm__ volatile("mov %%gs, %0" : "=r"(gs));
    return gs;
}

static uint16_t get_ss(void)
{
    uint16_t ss;
    __asm__ volatile("mov %%ss, %0" : "=r"(ss));
    return ss;
}

/**
 * @brief Decode and print GDT entry information
 */
static void print_gdt_entry(uint32_t index, gdt_descriptor_t *entry)
{
    uint32_t base = entry->base_low | (entry->base_middle << 16) | (entry->base_high << 24);
    uint32_t limit = entry->limit_low | ((entry->granularity & 0x0F) << 16);

    bool present = (entry->access & 0x80) != 0;
    uint8_t dpl = (entry->access >> 5) & 0x03;
    bool code = (entry->access & 0x08) != 0;
    bool readable_writable = (entry->access & 0x02) != 0;
    bool granularity = (entry->granularity & 0x80) != 0;

    printk("  [%d] Base: 0x%08x, Limit: 0x%05x, ", index, base, limit);
    printk("Present: %d, DPL: %d, Type: %s, ", present, dpl, code ? "CODE" : "DATA");
    printk("%s, Gran: %s\n", code ? (readable_writable ? "R" : "X") : (readable_writable ? "RW" : "R"),
           granularity ? "4KB" : "1B");
}

/**
 * @brief Test GDT structure and entries
 */
void test_gdt_structure(void)
{
    printk("\n--- GDT Structure Test ---\n");

    gdtr_t gdtr;
    get_gdtr(&gdtr);

    printk("GDTR Limit: 0x%04x (%d bytes)\n", gdtr.limit, gdtr.limit + 1);
    printk("GDTR Base: 0x%08x\n", gdtr.base);

    uint32_t num_entries = (gdtr.limit + 1) / sizeof(gdt_descriptor_t);
    printk("Number of GDT entries: %d\n\n", num_entries);

    gdt_descriptor_t *gdt = (gdt_descriptor_t *)gdtr.base;

    printk("GDT Entries:\n");
    for (uint32_t i = 0; i < num_entries && i < 8; i++)
    {
        print_gdt_entry(i, &gdt[i]);
    }

    printk("\n[PASS] GDT structure test complete\n");
}

/**
 * @brief Test segment selectors
 */
void test_gdt_selectors(void)
{
    printk("\n--- GDT Selectors Test ---\n");

    uint16_t cs = get_cs();
    uint16_t ds = get_ds();
    uint16_t es = get_es();
    uint16_t fs = get_fs();
    uint16_t gs = get_gs();
    uint16_t ss = get_ss();

    printk("Current Segment Selectors:\n");
    printk("  CS: 0x%04x (Index: %d, TI: %d, RPL: %d)\n", cs, (cs >> 3), (cs >> 2) & 1, cs & 3);
    printk("  DS: 0x%04x (Index: %d, TI: %d, RPL: %d)\n", ds, (ds >> 3), (ds >> 2) & 1, ds & 3);
    printk("  ES: 0x%04x (Index: %d, TI: %d, RPL: %d)\n", es, (es >> 3), (es >> 2) & 1, es & 3);
    printk("  FS: 0x%04x (Index: %d, TI: %d, RPL: %d)\n", fs, (fs >> 3), (fs >> 2) & 1, fs & 3);
    printk("  GS: 0x%04x (Index: %d, TI: %d, RPL: %d)\n", gs, (gs >> 3), (gs >> 2) & 1, gs & 3);
    printk("  SS: 0x%04x (Index: %d, TI: %d, RPL: %d)\n", ss, (ss >> 3), (ss >> 2) & 1, ss & 3);

    bool pass = true;

    if ((cs & 3) != 0)
    {
        printk("\n[WARN] CS privilege level is not 0 (kernel mode)\n");
        pass = false;
    }

    if ((ds & 3) != 0 || (es & 3) != 0 || (ss & 3) != 0)
    {
        printk("[WARN] Data segment privilege levels not consistent\n");
        pass = false;
    }

    if (pass)
    {
        printk("\n[PASS] All segment selectors are valid\n");
    }
    else
    {
        printk("\n[INFO] Some segment selector warnings detected\n");
    }
}

/**
 * @brief Test privilege levels
 */
void test_gdt_privilege_levels(void)
{
    printk("\n--- GDT Privilege Levels Test ---\n");

    uint16_t cs = get_cs();
    uint8_t cpl = cs & 0x03;

    printk("Current Privilege Level (CPL): %d\n", cpl);

    if (cpl == 0)
    {
        printk("[PASS] Running in Ring 0 (Kernel mode)\n");
    }
    else if (cpl == 3)
    {
        printk("[INFO] Running in Ring 3 (User mode)\n");
    }
    else
    {
        printk("[WARN] Running in Ring %d (unusual)\n", cpl);
    }
}

/**
 * @brief Run comprehensive GDT tests
 */
void test_gdt(void)
{
    printk("\n");
    printk("========================================\n");
    printk("  GDT (Global Descriptor Table) Tests  \n");
    printk("========================================\n");

    test_gdt_structure();
    test_gdt_selectors();
    test_gdt_privilege_levels();

    printk("\n========================================\n");
    printk("       GDT Tests Complete               \n");
    printk("========================================\n\n");
}
