#ifndef BUDDY_PMM_H
#define BUDDY_PMM_H

#include <stdint.h>

#define BUDDY_MAX_ORDER 9

typedef enum {
   BUDDY_RESERVED = 1,
   BUDDY_FREE = 2,
   BUDDY_ALLOCATED = 3,
   BUDDY_TAIL = 4
} buddy_state;

typedef struct {
   uint8_t buddy_state;
   uint8_t order;
} buddy_frame_info;

typedef struct buddy_block{
   struct buddy_block *next;
   struct buddy_block *prev;
} buddy_block;

#endif
