#include <stdint.h>
#include "arch/x86_64/io.h"

#define PIC1_COMMAND_PORT 0x20
#define PIC1_DATA_PORT    0x21

#define PIC2_COMMAND_PORT 0xA0
#define PIC2_DATA_PORT    0xA1

#define PIC_EOI    0x20
#define ICW1_INIT  0x11
#define PIC1_ICW2  0x20
#define PIC2_ICW2  0x28
#define PIC1_ICW3  0x04
#define PIC2_ICW3  0x02
#define ICW4_8086  0x01

#define PIC1_TIMER_ONLY  0xFE
#define PIC2_ALL_MASKED 0xFF


void pic_send_eoi(void)
{
    io_write8(PIC1_COMMAND_PORT, PIC_EOI);
}

void pic_remap(void)
{
    // ICW1: Begin initialization
    io_write8(PIC1_COMMAND_PORT, ICW1_INIT);
	io_wait();
    io_write8(PIC2_COMMAND_PORT, ICW1_INIT);
	io_wait();

    // ICW2: Interrupt vector offsets
    io_write8(PIC1_DATA_PORT, PIC1_ICW2);
	io_wait();
    io_write8(PIC2_DATA_PORT, PIC2_ICW2);
	io_wait();

    // ICW3: Master/slave connection
    io_write8(PIC1_DATA_PORT, PIC1_ICW3);
	io_wait();
    io_write8(PIC2_DATA_PORT, PIC2_ICW3);
	io_wait();

    // ICW4: x86-compatible mode
    io_write8(PIC1_DATA_PORT, ICW4_8086);
	io_wait();
    io_write8(PIC2_DATA_PORT, ICW4_8086);
	io_wait();

    // Allow only IRQ0 (timer)
    io_write8(PIC1_DATA_PORT, PIC1_TIMER_ONLY);
	io_wait();
    io_write8(PIC2_DATA_PORT, PIC2_ALL_MASKED);
}