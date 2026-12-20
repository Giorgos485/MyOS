#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "../include/bitmap_pmm.h"
#include "boot/limine.h"

// the function returns the usable frames provided 
// by the limine bootloader, having 4096 or more bytes of space
uint64_t bitmap_pmm_count_usable_frames(
    const struct limine_memmap_response *map
)
{  
     if(!map)
        return 0;

    uint64_t total_frames = 0;

    for(uint64_t i = 0; i < map->entry_count; i++) {

        struct limine_memmap_entry *entry = map->entries[i];

        if(entry->type == LIMINE_MEMMAP_USABLE)
            total_frames += entry->length/4096;
    }

    return total_frames;
}


uint64_t bitmap_pmm_bitmap_bytes(
    const struct limine_memmap_response *map
)
{
    uint64_t frames = pmm_count_tracked_frames(map);

    // One bit per physical frame, rounded up to whole bytes.
    return (frames / 8) + (frames % 8 != 0);
}



/* ==================================================================
    HELPER FUNCTIONS TO SET/RESET A BIT INDEXING 
    THE AVAILABILITY OF THE MEMORY REGION
   ================================================================== */

#define MASK(x) (1u << (x))

static uint8_t *bitmask = NULL;
static uint64_t total_frames = 0;
static uint64_t free_frames = 0;

// this function sets the bit indexed by frame_index
static inline void pmm_set_bit(uint8_t *bitmap, uint64_t frame_index) {
    if(!bitmap || frame_index >= total_frames)
        return;

    uint64_t byte_index = frame_index / 8;
    uint64_t bit_index = frame_index % 8;

    bitmap[byte_index] |= MASK(bit_index);
}

// this function resets the bit indexed by frame_index
static inline void pmm_clear_bit(uint8_t *bitmap, uint64_t frame_index) {
    if(!bitmap || frame_index >= total_frames)
        return;

    uint64_t byte_index = frame_index / 8;
    uint64_t bit_index = frame_index % 8;

    bitmap[byte_index] &= ~MASK(bit_index);
}

// this function checks the bit's status indexed by frame_index
static inline bool pmm_test_bit(uint8_t *bitmap, uint64_t frame_index) {
    if(!bitmap || frame_index >= total_frames)
        return true;

    uint64_t byte_index = frame_index / 8;
    uint64_t bit_index = frame_index % 8;

    if(!((MASK(bit_index) & bitmap[byte_index]) >> bit_index))
        return false;

    return true;
}

/* =============================================================
    END OF HELPERS
   ============================================================= */


// =============================================================
// Initializing the Physical Memory Manager
// =============================================================

static uint8_t *allocated_bitmap = NULL;

bool bitmap_pmm_init(
    const struct limine_memmap_response *map,
    uint64_t hhdm_offset
)
{
    if (!map || bitmask)
        return false;

    // 1. Calculate memory requirements.
    uint64_t tracked_frames = pmm_count_tracked_frames(map);
    uint64_t usable_frames = bitmap_pmm_count_usable_frames(map);
    uint64_t bitmap_bytes = bitmap_pmm_bitmap_bytes(map);

    if (!tracked_frames || !bitmap_bytes)
        return false;

    if (bitmap_bytes > UINT64_MAX / 2)
        return false;

    uint64_t metadata_bytes = 2 * bitmap_bytes;

    uint64_t metadata_frames = (metadata_bytes / 4096) +
                               (metadata_bytes % 4096 != 0);

    if(metadata_frames > usable_frames)
        return false;

    // 2. Find physical memory for the bitmap.
    uint64_t bitmap_phys_base = 0;

    if (!pmm_find_metadata_region(map, metadata_bytes, &bitmap_phys_base))
        return false;

    // 3. Convert physical address to HHDM virtual address.
    if (bitmap_phys_base > UINT64_MAX - hhdm_offset)
        return false;

    bitmask = (uint8_t *)(uintptr_t)(
                        bitmap_phys_base + hhdm_offset);

    allocated_bitmap = bitmask + bitmap_bytes;

    // Must be initialized before calling bit helpers.
    total_frames = tracked_frames;

    // 4. Initially mark every frame as unavailable.
    for (uint64_t i = 0; i < bitmap_bytes; i++) {
        bitmask[i] = 0xFF;
        allocated_bitmap[i] = 0x00;
    }

    // 5. Mark usable physical frames as free.
    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry *entry = map->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE)
            continue;

        uint64_t first_frame = entry->base / 4096;
        uint64_t frame_count = entry->length / 4096;

        for (uint64_t j = 0; j < frame_count; j++)
            pmm_clear_bit(bitmask, first_frame + j);
    }

    // 6. Reserve the bitmap's own physical frames.
    uint64_t bitmap_start_frame = bitmap_phys_base / 4096;

    for (uint64_t i = 0; i < metadata_frames; i++) 
        pmm_set_bit(bitmask, bitmap_start_frame + i);
    

    // 7. Initialize accounting.
    free_frames = usable_frames - metadata_frames;

    return true;
}


static uint64_t search_hint = 0;

bool bitmap_pmm_alloc_frame(uint64_t *out_phys_addr) {
    if (!out_phys_addr || !bitmask || !allocated_bitmap ||
        total_frames == 0 || free_frames == 0)
        return false;

    uint64_t frame_index = search_hint;

    do {
        // Αν βρούμε ελεύθερο frame
        if (!pmm_test_bit(bitmask, frame_index)) {

            pmm_set_bit(bitmask, frame_index);
            pmm_set_bit(allocated_bitmap, frame_index);

            *out_phys_addr = frame_index * 4096;
            free_frames--;

            // Ενημέρωση για την επόμενη αναζήτηση
            search_hint = frame_index + 1;

            if (search_hint == total_frames)
                search_hint = 0;

            return true;
        }

        // Εξέταση του επόμενου frame
        frame_index++;

        // Wrap-around
        if (frame_index == total_frames)
            frame_index = 0;

    } while (frame_index != search_hint);

    return false;
}

bool bitmap_pmm_free_frame(uint64_t phys_addr) {
    if(!bitmask || !allocated_bitmap || phys_addr % 4096 != 0)
        return false;

    uint64_t frame_index = phys_addr / 4096;

    if(frame_index >= total_frames)
        return false;

    if(!pmm_test_bit(allocated_bitmap, frame_index))
        return false;

    pmm_clear_bit(bitmask, frame_index);
    pmm_clear_bit(allocated_bitmap, frame_index);

    free_frames++;

    return true;
}

