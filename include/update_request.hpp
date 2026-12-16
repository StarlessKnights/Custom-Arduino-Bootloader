#pragma once
#include <stdint.h>

// Debug aid: the host (tools/enter_update_mode.py, `pio run -t enter_update_mode`)
// writes this magic to UPDATE_REQUEST_ADDR over SWD and resets the board. On
// startup the bootloader sees it and sets the EEPROM boot flag to update mode.
//
// Fixed address, not a linker symbol: low RAM is overwritten on reset by the
// stock bootloader/startup code, but 0x2000318C..0x20007DF8 was measured to
// survive a reset (see tools/enter_update_mode.py). Keep clear of the app's
// stack (0x20007000..0x20008000) and .data/.bss at the bottom of RAM.
constexpr uint32_t MAGIC_UPDATE_REQUEST = 0xB007F1A9;
constexpr uint32_t UPDATE_REQUEST_ADDR = 0x20004000;

#define UPDATE_REQUEST (*reinterpret_cast<volatile uint32_t *>(UPDATE_REQUEST_ADDR))
