#include "demo/demo_threads.h"
#include "kernel/sched/thread.h"
#include "kernel/sched/scheduler.h"
#include "boot/limine_fb.h"

/* ==========================================
   LIMINE FRAMEBUFFER REQUESTS
   ========================================== */

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_start_marker[4] = LIMINE_REQ_START;

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[3] = LIMINE_BASE_REVISION_3;

__attribute__((used, section(".limine_requests")))
static volatile struct limine_fb_request framebuffer_request = {
    .id = LIMINE_FB_REQUEST_ID,
    .revision = 0,
    .response = NULL
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_end_marker[2] = LIMINE_REQ_END;

/* ==========================================
   THREAD DATA
   ========================================== */

static thread worker_a_thread;
static thread worker_b_thread;

static bool worker_a_created = false;
static bool worker_b_created = false;

/* ==========================================
   FRAMEBUFFER DATA
   ========================================== */

static volatile uint32_t *fb_pixels;

static uint32_t fb_width;
static uint32_t fb_height;
static uint32_t fb_stride;

static uint8_t fb_red_shift;
static uint8_t fb_green_shift;
static uint8_t fb_blue_shift;

static bool fb_ready = false;

/* ==========================================
   GRAPHICS HELPERS
   ========================================== */

static uint32_t fb_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << fb_red_shift)
         | ((uint32_t)g << fb_green_shift)
         | ((uint32_t)b << fb_blue_shift);
}

static void fb_rect(
    uint32_t x,
    uint32_t y,
    uint32_t w,
    uint32_t h,
    uint32_t color
)
{
    if (x >= fb_width || y >= fb_height)
        return;

    uint32_t right =
        w > fb_width - x ? fb_width : x + w;

    uint32_t bottom =
        h > fb_height - y ? fb_height : y + h;

    for (uint32_t row = y; row < bottom; row++) {

        volatile uint32_t *scanline =
            fb_pixels + (uint64_t)row * fb_stride;

        for (uint32_t col = x; col < right; col++)
            scanline[col] = color;
    }
}

/* ==========================================
   FRAMEBUFFER INITIALIZATION
   ========================================== */

bool demo_framebuffer_init(void)
{
    if (fb_ready)
        return true;

    if (limine_base_revision[2] != 0)
        return false;

    struct limine_fb_response *response =
        framebuffer_request.response;

    if (!response ||
        response->framebuffer_count == 0 ||
        !response->framebuffers ||
        !response->framebuffers[0])
        return false;

    struct limine_fb *fb = response->framebuffers[0];

    if (!fb->address ||
        fb->memory_model != LIMINE_FB_RGB ||
        fb->bpp != 32 ||
        fb->red_mask_size != 8 ||
        fb->green_mask_size != 8 ||
        fb->blue_mask_size != 8 ||
        fb->red_mask_shift > 24 ||
        fb->green_mask_shift > 24 ||
        fb->blue_mask_shift > 24 ||
        fb->pitch % 4 != 0 ||
        fb->pitch / 4 < fb->width ||
        fb->width < 32 ||
        fb->height == 0 ||
        fb->width > UINT32_MAX ||
        fb->height > UINT32_MAX ||
        fb->pitch / 4 > UINT32_MAX)
        return false;

    fb_pixels = (volatile uint32_t *)fb->address;

    fb_width = (uint32_t)fb->width;
    fb_height = (uint32_t)fb->height;
    fb_stride = (uint32_t)(fb->pitch / 4);

    fb_red_shift = fb->red_mask_shift;
    fb_green_shift = fb->green_mask_shift;
    fb_blue_shift = fb->blue_mask_shift;

    // Καθαρίζουμε την οθόνη.
    fb_rect(0, 0, fb_width, fb_height, fb_rgb(0, 0, 0));

    fb_ready = true;
    return true;
}

/* ==========================================
   ANIMATION
   ========================================== */

static void demo_delay(void)
{
    for (uint32_t i = 0; i < 200000; i++)
        __asm__ volatile("pause" ::: "memory");
}

static void worker_animation(
    uint32_t left,
    uint32_t width,
    uint32_t background,
    uint32_t foreground
)
{
    const uint32_t bar_width = width < 16 ? width : 16;
    uint32_t position = 0;

    fb_rect(left, 0, width, fb_height, background);

    while (1) {

        // Ζωγραφίζουμε την μπάρα.
        fb_rect(
            left + position,
            0,
            bar_width,
            fb_height,
            foreground
        );

        demo_delay();

        // Σβήνουμε την προηγούμενη θέση.
        fb_rect(
            left + position,
            0,
            bar_width,
            fb_height,
            background
        );

        position += bar_width;

        if (position + bar_width > width)
            position = 0;
    }
}

/* ==========================================
   WORKER A - LEFT HALF
   ========================================== */

static void worker_a(void)
{
    worker_animation(
        0,
        fb_width / 2,
        fb_rgb(9, 35, 35),
        fb_rgb(36, 255, 173)
    );
}

/* ==========================================
   WORKER B - RIGHT HALF
   ========================================== */

static void worker_b(void)
{
    uint32_t left = fb_width / 2;

    worker_animation(
        left,
        fb_width - left,
        fb_rgb(34, 15, 55),
        fb_rgb(213, 87, 255)
    );
}

/* ==========================================
   PUBLIC THREAD CREATION FUNCTIONS
   ========================================== */

void demo_create_thread_a(void)
{
    if (!fb_ready || worker_a_created)
        return;

    thread_init(&worker_a_thread, worker_a, 0);

    scheduler_add_endqueue(&worker_a_thread);

    worker_a_created = true;
}

void demo_create_thread_b(void)
{
    if (!fb_ready || worker_b_created)
        return;

    thread_init(&worker_b_thread, worker_b, 1);

    scheduler_add_endqueue(&worker_b_thread);

    worker_b_created = true;
}
