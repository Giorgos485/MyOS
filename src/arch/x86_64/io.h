#ifndef IO_H
#define IO_H

#include <stdint.h>

static inline void io_write8(uint16_t port, uint8_t value){
    asm volatile(
        "outb %0, %1"
        :
        :"a"(value), "d"(port)
        :"memory"
    );
}

static inline void io_wait(void) {
    asm volatile(
        "outb %0, %1"
        :
        :"a"((uint8_t)0), "d"((uint16_t)0x80)
        :"memory"
    );
} 

static inline void interrupts_enable(void) {
    asm volatile ("sti" ::: "memory");
}

static inline void interrupts_disable(void) {
    asm volatile("cli" ::: "memory");
}

static inline void hlt(void) {
    while(1){
        asm volatile ("hlt" ::: "memory");
    }
}

#endif