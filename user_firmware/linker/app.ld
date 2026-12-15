ENTRY(app_entry)

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00010000, LENGTH = 0x00030000
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00008000
}

SECTIONS
{
    .text :
    {
        KEEP(*(.text.app_entry))
        *(.text*)
        *(.rodata*)
    } > FLASH

    .data :
    {
        *(.data*)
    } > RAM AT > FLASH

    .bss :
    {
        *(.bss*)
        *(COMMON)
    } > RAM
}