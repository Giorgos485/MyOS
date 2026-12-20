#include <stdint.h>

struct __attribute__((packed)) gdtr {
    uint16_t limit;
    uint64_t base;
};

static uint64_t gdt[] = {
    0x0000000000000000ULL,  // Null descriptor
    0x00AF9A000000FFFFULL,  // Kernel code (0x08)
    0x00CF92000000FFFFULL   // Kernel data (0x10)
};

static inline void gdt_load(const struct gdtr *g) {
    asm volatile (
        "lgdt %0\n\t"

        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%ss\n\t"

        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"

        "lretq\n\t"

        "1:\n\t"

        :
        : "m"(*g)
        : "rax", "memory"
    );
}

void gdt_init(void) {
    struct gdtr descriptor;

    descriptor.limit = sizeof(gdt) - 1;
    descriptor.base = (uint64_t)(uintptr_t)gdt;

    gdt_load(&descriptor);
}