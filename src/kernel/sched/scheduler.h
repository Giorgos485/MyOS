#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "thread.h"

void scheduler_init(void);

thread *scheduler_current(void);
void scheduler_set_current(thread *t);

void scheduler_add_endqueue(thread *t);
thread *scheduler_dequeue(void);

thread *scheduler_next(void);

uint64_t *schedule_from_irq(uint64_t *saved_rsp);

#endif

