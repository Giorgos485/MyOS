# MyOS

MyOS is an experimental x86_64 operating system written in C and Assembly, developed for educational and research purposes.

## Project Goals

- Low-level systems programming
- Operating system internals
- Computer architecture
- Memory management
- Kernel development
- Modular system architecture

## Current Development

- Limine boot protocol interface
- Global Descriptor Table (GDT)
- Interrupt Descriptor Table (IDT)
- Programmable Interrupt Controller (PIC)
- Programmable Interval Timer (PIT)
- Physical Memory Management (PMM)
- Bitmap physical memory allocator
- Buddy allocator development
- Kernel threading
- Timer-driven scheduling
- Framebuffer demonstrations

## Project Structure

| Directory | Description |
| --- | --- |
| boot/ | Boot protocol interfaces |
| src/arch/x86_64/ | Architecture-specific code |
| src/drivers/ | Hardware drivers |
| src/kernel/mm/ | Memory management |
| src/kernel/mm/allocators/ | Memory allocators |
| src/kernel/sched/ | Scheduling and threading |
| src/demo/ | Kernel demonstrations |

## Development Status

MyOS is under active development and is not intended for production use.

## Author

**Giorgos485 - Founder and Lead Developer**

The initial codebase was developed by Giorgos485 with AI-assisted architectural design.

## Third-Party Components

Third-party components retain their original copyright and license notices.
