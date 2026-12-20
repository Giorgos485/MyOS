#include <stddef.h>
#include "thread.h"
#include "scheduler.h"
#include "src/arch/x86_64/io.h"

void thread_init(
    thread *t,
    void (*entry)(void),
    uint32_t id
)
{
    if (t == NULL || entry == NULL || id >= MAX_THREADS)
        return;

    static uint8_t aligned_16 stacks[MAX_THREADS][STACK_SIZE];

    // High end of this thread's stack.
    uint64_t *stack_end =
        (uint64_t *)(void *)(stacks[id] + sizeof(stacks[id]));

    // On entry to a C function, System V ABI expects RSP % 16 == 8.
    uint64_t *initial_rsp = stack_end - 1;

    // Dummy return address: thread_bootstrap must not return.
    *initial_rsp = 0;

    uint64_t *sp = initial_rsp;

    // Synthetic interrupt-return frame.
    *--sp = 0x10;                                  // SS
    *--sp = (uint64_t)(uintptr_t)initial_rsp;      // RSP
    *--sp = 0x202;                                 // RFLAGS
    *--sp = 0x08;                                  // CS
    *--sp = (uint64_t)(uintptr_t)thread_bootstrap; // RIP

    // 15 GPRs expected by POP_GPRS in irq0_stub.s.
    for (uint8_t i = 0; i < 15; i++)
        *--sp = 0;

    t->rsp = sp;
    t->thread_entry = entry;
    t->id = id;

    // NEW: a newly created thread is not in the ready queue yet.
    t->next_ready = NULL;
    t->in_ready_queue = false;
    t->state = THREAD_READY;
    t->wake_tick = 0;
    t->next_sleep = NULL;
    t->in_sleep_queue = 0;
}

void thread_bootstrap(void)
{
    thread *current_thread = scheduler_current();
    current_thread->thread_entry();
    current_thread->state = THREAD_FINISHED;

    while (1)
        hlt();
}