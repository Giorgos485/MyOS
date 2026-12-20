#include "arch/x86_64/io.h"

#define CONFIG_PORT 0x43
#define CONFIG_COUNTER_PORT 0x40

// initializing PIT timer to send IRQ0 interrupts 100 times per sec
void pit_init(void) {
	io_write8(CONFIG_PORT, 0x36);
	io_wait();
	
// Care - We use little - endian architecture so 2E9C should be reversed
	io_write8(CONFIG_COUNTER_PORT, 0x9C); //less significant byte
	io_wait();
	io_write8(CONFIG_COUNTER_PORT, 0x2E); //most significant byte
}