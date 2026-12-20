
#include "arch/x86_64/io.h"
#include "kernel/sched/scheduler.h"
#include "demo/demo_threads.h"

extern void gdt_init(void);
extern void idt_init(void);
extern void pic_remap(void);
extern void pit_init(void);

static __attribute__((noreturn)) void stop_kernel(void)
{
    interrupts_disable();

    while (1)
        __asm__ volatile("hlt");
}

void kernel_entry(void)
{
    interrupts_disable();

    if (!demo_framebuffer_init())
        stop_kernel();

    gdt_init();
    idt_init();
    pic_remap();
    pit_init();

    // Idle thread, ID 2
    scheduler_init();

    // Δημιουργία των δύο worker threads
    demo_create_thread_a();
    demo_create_thread_b();

    // Ενεργοποίηση timer-driven scheduling
    interrupts_enable();

    while (1)
        asm volatile("hlt" ::: "memory");
}
