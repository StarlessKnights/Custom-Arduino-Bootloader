#include <stdint.h>

// reserved for the signed image header, filled in after linking by extra_script.py
__attribute__((section(".app_header"), used)) const uint8_t app_header_block[0x100] = {0};
