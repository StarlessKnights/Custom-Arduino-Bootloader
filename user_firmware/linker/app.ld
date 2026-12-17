ENTRY(app_entry)

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00014000, LENGTH = 0x0002C000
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

    .app_header ORIGIN(FLASH) + 0x200 :
    {
        KEEP(*(.app_header))
    } > FLASH

    .text :
    {
        KEEP(*(.text.app_entry))
        *(.text*)
        *(.rodata*)
    } > FLASH

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    _sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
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

ASSERT(SIZEOF(.app_header) == 0x100, "app header block has the wrong size");
ASSERT(ADDR(.app_vectors) + SIZEOF(.app_vectors) <= ADDR(.app_header), "vector table does not fit before the app header");
ASSERT(_ebss <= _stack_bottom, "Not enough RAM for stack and bss!");