#include "../include/pmm.h"
#include "../include/bitmap_pmm.h"

uint64_t pmm_count_usable_frames(
    const struct limine_memmap_response *map
)
{
    return bitmap_pmm_count_usable_frames(map);
}


uint64_t pmm_bitmap_bytes(
    const struct limine_memmap_response *map
)
{
    return bitmap_pmm_bitmap_bytes(map);
}


bool pmm_find_metadata_region(
    const struct limine_memmap_response *map,
    uint64_t metadata_bytes,
    uint64_t *out_phys_base
)
{
    if (!map || !map->entries || !metadata_bytes || !out_phys_base)
        return false;

    uint64_t required_frames = (metadata_bytes / 4096) +
                               (metadata_bytes % 4096 != 0);

    if (required_frames > UINT64_MAX / 4096)
        return false;

    uint64_t required_bytes = required_frames * 4096;
    uint64_t start_base = 0;
    uint64_t region_end = 0;
    bool have_region = false;

    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry *entry = map->entries[i];

        if (!entry)
            return false;

        if (!entry->length)
            continue;

        if (entry->type != LIMINE_MEMMAP_USABLE) {
            have_region = false;
            continue;
        }

        if (entry->base > UINT64_MAX - entry->length)
            return false;

        if (entry->base % 4096 != 0 || entry->length % 4096 != 0)
            return false;

        if (!have_region || entry->base != region_end)
            start_base = entry->base;

        region_end = entry->base + entry->length;
        have_region = true;

        if (region_end - start_base >= required_bytes) {
            *out_phys_base = start_base;
            return true;
        }
    }

    return false;
}


bool pmm_init(
    const struct limine_memmap_response *map,
    uint64_t hhdm_offset
)
{
    return bitmap_pmm_init(map, hhdm_offset);
}


bool pmm_alloc_frame(uint64_t *out_phys_addr)
{
    return bitmap_pmm_alloc_frame(out_phys_addr);
}


bool pmm_free_frame(uint64_t phys_addr)
{
    return bitmap_pmm_free_frame(phys_addr);
}


uint64_t pmm_count_tracked_frames(
    const struct limine_memmap_response *map
)
{
    if (!map || !map->entries)
        return 0;

    uint64_t max_usable_end = 0;

    for (uint64_t i = 0; i < map->entry_count; i++) {
        const struct limine_memmap_entry *entry = map->entries[i];

        if(!entry || entry->base > UINT64_MAX - entry->length)
            return 0;

        if(!entry->length || entry->type != LIMINE_MEMMAP_USABLE)
            continue;

        uint64_t region_end = entry->base + entry->length;

        if (region_end > max_usable_end)
            max_usable_end = region_end;
    }

    // Round up to a whole physical frame.
    return (max_usable_end / 4096) +
           (max_usable_end % 4096 != 0);
}