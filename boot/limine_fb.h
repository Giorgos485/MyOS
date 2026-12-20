
#ifndef MYOS_LIMINE_FB_H
#define MYOS_LIMINE_FB_H

#include <stdint.h>

#define LIMINE_FB_RGB 1

#define LIMINE_FB_REQUEST_ID { \
    0xc7b1dd30df4c8b88ULL, \
    0x0a82e883a194f07bULL, \
    0x9d5827dcd881dd75ULL, \
    0xa3148604f6fab11bULL \
}

#define LIMINE_REQ_START { \
    0xf6b8f4b39de7d1aeULL, \
    0xfab91a6940fcb9cfULL, \
    0x785c6ed015d3e316ULL, \
    0x181e920a7852b9d9ULL \
}

#define LIMINE_REQ_END { \
    0xadc0e0531bb10d03ULL, \
    0x9572709f31764c62ULL \
}

#define LIMINE_BASE_REVISION_3 { \
    0xf9562b2d5c95a6c8ULL, \
    0x6a7b384944536bdcULL, \
    3ULL \
}

struct limine_fb {
    void *address;

    uint64_t width;
    uint64_t height;
    uint64_t pitch;

    uint16_t bpp;

    uint8_t memory_model;

    uint8_t red_mask_size;
    uint8_t red_mask_shift;

    uint8_t green_mask_size;
    uint8_t green_mask_shift;

    uint8_t blue_mask_size;
    uint8_t blue_mask_shift;

    uint8_t unused[7];

    uint64_t edid_size;
    void *edid;

    uint64_t mode_count;
    void **modes;
};

struct limine_fb_response {
    uint64_t revision;
    uint64_t framebuffer_count;
    struct limine_fb **framebuffers;
};

struct limine_fb_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_fb_response *response;
};

#endif
