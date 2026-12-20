#ifndef DEMO_THREADS_H
#define DEMO_THREADS_H

#include <stdbool.h>

// Αρχικοποίηση του Limine framebuffer
bool demo_framebuffer_init(void);

// Δημιουργία και καταχώριση των worker threads
void demo_create_thread_a(void);
void demo_create_thread_b(void);

#endif
