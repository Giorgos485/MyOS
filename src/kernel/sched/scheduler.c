#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "kernel/sched/scheduler.h"
#include "arch/x86_64/io.h"
#include "thread.h"

/* ======================================
   CURRENT THREAD
   ====================================== */

static thread *current_thread = NULL;

/* ======================================
   INTRUSIVE LINKED-LIST READY QUEUE
   ====================================== */

typedef struct {
    thread *head;
    thread *tail;
    uint32_t count;
} thread_queue;

static thread_queue ready_queue = {
    .head = NULL,
    .tail = NULL,
    .count = 0
};

/* ======================================
   CURRENT THREAD MANAGEMENT
   ====================================== */

void scheduler_set_current(thread *t)
{
    current_thread = t;
}

thread *scheduler_current(void)
{
    return current_thread;
}

/* ======================================
   FIFO READY QUEUE
   ====================================== */

// Append a READY thread to the tail, without duplicates.
void scheduler_add_endqueue(thread *t)
{
    if (t == NULL || t->state != THREAD_READY ||
        t->in_ready_queue || ready_queue.count >= MAX_THREADS)
        return;

    t->next_ready = NULL;

    if (!ready_queue.head) {
        ready_queue.head = ready_queue.tail = t;
    }
    else {
        ready_queue.tail->next_ready = t;
        ready_queue.tail = t;
    }

    t->in_ready_queue = true;
    ready_queue.count++;
}

// Remove and return the head of the queue.
thread *scheduler_dequeue(void)
{
    if (!ready_queue.head)
        return NULL;

    thread *lead_thread = ready_queue.head;
    ready_queue.head = lead_thread->next_ready;

    if (ready_queue.count == 1)
        ready_queue.tail = NULL;

    lead_thread->next_ready = NULL;
    lead_thread->in_ready_queue = false;
    ready_queue.count--;

    return lead_thread;
}

/* ======================================
   ROUND-ROBIN SCHEDULING
   ====================================== */

static thread idle_thread;

void scheduler_init(void) {
    thread_init(&idle_thread, &hlt, 2);
}

// finds ready-thread and adds it to the end of the queue and returns the next thread to feed CPU
thread *scheduler_next(void)
{
    thread *current_thread = scheduler_current();

    if (!(current_thread == &idle_thread) && current_thread 
        && current_thread->state == THREAD_READY)

            scheduler_add_endqueue(current_thread);
	
	if(ready_queue.count != 0)
    	return scheduler_dequeue();
	
	else 
		return &idle_thread;
}

/* ======================================
   IRQ CONTEXT SWITCHING
   ====================================== */

extern void pic_send_eoi(void);

// holds the times an interrupt by pit has occured
static volatile uint64_t tick_counter = 0; 
/* 
it's called each time on interrupt by 
schedule_from_irq() to update the tick_counter 
*/
static inline void scheduler_on_tick(void){
    tick_counter++;
}


// returns the times an interrupt has occured
static inline uint64_t scheduler_get_tick(void) {
    return tick_counter;
}


// switches between ready threads
uint64_t *schedule_from_irq(uint64_t *saved_rsp)
{
    scheduler_on_tick();

	thread *current_thread = scheduler_current();
	if(current_thread)
		current_thread->rsp = saved_rsp;
	
	thread *next_thread = scheduler_next();
	scheduler_set_current(next_thread);

	pic_send_eoi();

	return next_thread->rsp;
}


/* 
   ==============================================================================
    THE START OF SLEEPING QUEUE IMPLEMENTATION 
   ============================================================================== 
*/

   