#include <stdint.h>

// bare metal application entry point

// rules for firmware flash:
// application must start on a 0x800 boundary
// calculate how many erase blocks needed
// dont erase blocks belonging to the bootloader

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

static void __attribute__((noinline)) app_main(void)
{
    volatile uint32_t counter = 0;

    while (1)
    {
        counter++;
        __asm volatile("nop");
    }
}

void default_handler(void)
{
    while (1)
    {
        __asm volatile("nop");
    }
}

// reset handler: the vector table loads MSP from _estack before jumping here
void app_entry(void)
{
    uint32_t *src;
    uint32_t *dst;

    // copy initialized data from flash to ram
    src = &_sidata;
    dst = &_sdata;

    while (dst < &_edata)
    {
        *dst++ = *src++;
    }

    // zero out bss
    for (dst = &_sbss; dst < &_ebss; dst++)
    {
        *dst = 0;
    }

    // start application
    app_main();

    // dont return
    while (1)
    {
        __asm volatile("nop");
    }
}
