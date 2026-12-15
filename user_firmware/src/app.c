// bare metal application entry point

// rules for firmware flash:
// application must start on a 0x800 boundary
// calculate how many erase blocks needed
// dont erase blocks belonging to the bootloader

void app_entry(void)
{
    while (1)
    {
        // just do nothing for now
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