ENTRY(app_entry)

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00010000, LENGTH = 0x00030000
    RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 0x00008000
}

__StackSize = 0x1000;
_estack = ORIGIN(RAM) + LENGTH(RAM);
_stack_bottom = _estack - __StackSize;

SECTIONS
{
    .app_vectors :
    {
        . = ALIGN(256);
        KEEP(*(.app_vectors))
    } > FLASH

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
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
    }
}

ASSERT(_ebss <= _stack_bottom, "Not enough RAM for stack and bss!");