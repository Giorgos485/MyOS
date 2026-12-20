#include <stdint.h>
#include "io.h"

struct __attribute__((packed)) idtr {
    uint16_t limit;
    uint64_t base;
};

struct __attribute__((packed)) idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
};

//helper function that loads the actual idt into CPU
static inline void idt_load(struct idtr *idtr) {
    asm volatile (
        "lidt %0"
        :
        :"m"(*idtr)
        :"memory"
    );
}

//helper function we use to prepare the actual structs contents
static inline void idt_configure_entry(
    struct idt_entry *entry,
    uint64_t address,
	uint16_t selector
	
)
{
	entry->offset_high = (uint32_t)(address >> 32);
	entry->offset_mid = (uint16_t)(address >> 16);
	entry->offset_low = (uint16_t)(address);
	entry->selector = selector;
	entry->type_attr = 0x8E;
	entry->ist = 0;
	entry->reserved = 0;
}

static struct idt_entry idt[256];

extern void irq0_stub(void);

/* 
helper function to much our irq0_stub.s handler 
which the CPU will use in case of an interrupt 
*/
static void idt_set_gate(
	uint8_t vector, 
	void (*handler)(void)
)
{
	uint64_t address = (uint64_t)(uintptr_t)handler;
	idt_configure_entry(&idt[vector], address, 0x08);
}	
	

//the initialization function that is called in kernel_entry to load the idt
void idt_init(void) {
	idt_set_gate(32, irq0_stub);
	struct idtr idt_mem = {.limit = sizeof(idt) - 1, .base = (uint64_t)(uintptr_t)idt};
	idt_load(&idt_mem);
}