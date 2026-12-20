#ifndef THREAD_H
#define THREAD_H

#include <stdint.h>
#include <stdbool.h>

#define MAX_THREADS 100
#define STACK_SIZE 4096
#define aligned_16 __attribute__((aligned(16)))

typedef enum {
    THREAD_READY = 1,
    THREAD_FINISHED = 0,
    THREAD_SLEEPING = 2
} thread_state;

// Intrusive ready-list node: the link is part of the thread itself.
typedef struct thread {
    uint64_t *rsp;
    void (*thread_entry)(void);
    thread_state state;
    uint32_t id;

    struct thread *next_ready;
    bool in_ready_queue;

    uint64_t wake_tick;
    struct thread *next_sleep;
    bool in_sleep_queue;
} thread;

void thread_init(thread *t, void (*entry)(void), uint32_t id);
void thread_bootstrap(void);

#endif // THREAD_H