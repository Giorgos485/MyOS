#ifndef BITMAP_PMM_H
#define BITMAP_PMM_H

#include "pmm.h"

uint64_t bitmap_pmm_count_usable_frames(
    const struct limine_memmap_response *map
);

uint64_t bitmap_pmm_bitmap_bytes(
    const struct limine_memmap_response *map
);

bool bitmap_pmm_init(
    const struct limine_memmap_response *map,
    uint64_t hhdm_offset
);

bool bitmap_pmm_alloc_frame(uint64_t *out_phys_addr);

bool bitmap_pmm_free_frame(uint64_t phys_addr);

#endif
