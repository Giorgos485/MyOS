#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include <stdbool.h>
#include "boot/limine.h"

uint64_t pmm_count_usable_frames(
    const struct limine_memmap_response *map
);

uint64_t pmm_bitmap_bytes(
    const struct limine_memmap_response *map
);

bool pmm_find_metadata_region(
    const struct limine_memmap_response *map,
    uint64_t metadata_bytes,
    uint64_t *out_phys_base
);

bool pmm_init(
    const struct limine_memmap_response *map,
    uint64_t hhdm_offset
);

bool pmm_alloc_frame(uint64_t *out_phys_addr);

bool pmm_free_frame(uint64_t phys_addr);

uint64_t pmm_count_tracked_frames(
    const struct limine_memmap_response *map
);

#endif
