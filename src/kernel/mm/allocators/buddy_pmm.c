#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "../include/buddy_pmm.h"
#include "../include/pmm.h"
#include "boot/limine.h"

static buddy_block *free_lists[BUDDY_MAX_ORDER + 1] = {NULL};

static buddy_frame_info *frame_info = NULL;
static uint64_t total_frames = 0;
static uint64_t metadata_frames = 0;
static uint64_t metadata_start_frame = 0;
static uint64_t hhdm_offset = 0;

static inline void buddy_add_block(buddy_block *block, uint8_t order) {
    if(!block || order > BUDDY_MAX_ORDER)
        return;

    
    if(!free_lists[order]) {
        block->prev = NULL;
        block->next = NULL;

        free_lists[order] = block;
        return;
    }

    block->next = free_lists[order];
    block->prev = NULL;
    free_lists[order]->prev = block;
    free_lists[order] = block;
}



static inline void buddy_remove_block(buddy_block *block, uint8_t order) {
    if(!block || order > BUDDY_MAX_ORDER)
        return;

    if(!(block->next) && !(block->prev)) {
        free_lists[order] = NULL;
        return;
    }

    if(!(block->next) && block->prev){
        block->prev->next = NULL;
        block->prev = NULL;
        return;
    }

    if(block->next && !(block->prev)) {
        free_lists[order] = block->next;
        block->next->prev = NULL;
        block->next = NULL;
        return;
    }

    block->next->prev = block->prev;
    block->prev->next = block->next;
    block->next = block->prev = NULL;
}



static inline uint64_t buddy_get_address(
    uint64_t phys_addr,
    uint8_t order
)
{
    if (order > BUDDY_MAX_ORDER)
        return UINT64_MAX;

    uint64_t block_size = 4096ULL << order;

    if (phys_addr % block_size != 0)
        return UINT64_MAX;

    return phys_addr ^ block_size;
}



uint64_t buddy_metadata_bytes(uint64_t total_frames) {    
    uint64_t max_frames = UINT64_MAX / sizeof(buddy_frame_info);

    if(total_frames > max_frames)
        return 0;

    return total_frames * sizeof(buddy_frame_info);
}



static bool buddy_init_metadata(
    const struct limine_memmap_response *map,
    uint64_t offset
)
{
    if (!map || frame_info)
        return false;

    uint64_t tracked_frames = pmm_count_tracked_frames(map);

    if (!tracked_frames)
        return false;

    uint64_t metadata_bytes = buddy_metadata_bytes(tracked_frames);

    if (!metadata_bytes)
        return false;

    uint64_t phys_frames = metadata_bytes / 4096 +
                          (metadata_bytes % 4096 != 0);

    uint64_t metadata_phys_base = 0;

    if (!pmm_find_metadata_region(map, metadata_bytes,
                                  &metadata_phys_base))
        return false;

    uint64_t start_frame = metadata_phys_base / 4096;

    // Ensure metadata frames are within the tracked range.
    if (start_frame >= tracked_frames ||
        phys_frames > tracked_frames - start_frame)
        return false;

    // Protect against overflow of the starting virtual address.
    if (metadata_phys_base > UINT64_MAX - offset)
        return false;

    uint64_t metadata_virt_base = metadata_phys_base + offset;

    if (!metadata_virt_base)
        return false;

    // Protect against overflow of the last virtual address.
    if (metadata_virt_base > UINT64_MAX - (metadata_bytes - 1))
        return false;

    buddy_frame_info *metadata =
        (buddy_frame_info *)(uintptr_t)metadata_virt_base;

    // Initially mark every tracked frame as reserved.
    for (uint64_t i = 0; i < tracked_frames; i++) {
        metadata[i].buddy_state = BUDDY_RESERVED;
        metadata[i].order = 0;
    }

    // Commit the allocator's metadata state.
    frame_info = metadata;
    total_frames = tracked_frames;
    metadata_start_frame = start_frame;
    metadata_frames = phys_frames;
    hhdm_offset = offset;

    return true;
}



static bool buddy_register_initial_block(
    uint64_t start_frame,
    uint8_t order
)
{
    if (!frame_info || order > BUDDY_MAX_ORDER)
        return false;

    uint64_t block_frames = 1ULL << order;

    if (start_frame >= total_frames ||
        block_frames > total_frames - start_frame ||
        start_frame % block_frames != 0)
        return false;

    uint64_t b_end_frame = start_frame + block_frames;
    uint64_t m_end_frame = metadata_start_frame + metadata_frames;

    if (start_frame < m_end_frame &&
        metadata_start_frame < b_end_frame)
        return false;


    for (uint64_t i = start_frame; i < b_end_frame; i++) {
        if(frame_info[i].buddy_state != BUDDY_RESERVED)
            return false;
    }

    if(UINT64_MAX <= (start_frame * 4096))
        return false;

    uint64_t phys_address = start_frame * 4096;

    if (UINT64_MAX <= (phys_address + hhdm_offset))
        return false;
    
    uint64_t virt_address = phys_address + hhdm_offset;

    if(!virt_address || 
      (virt_address % _Alignof(buddy_block)) || 
      UINT64_MAX <= (virt_address + 16))
        return false;

    buddy_block *ready_address = (buddy_block *)(uintptr_t)virt_address;
    return true; 
}
