#pragma once
#include <stdint.h>

// user application placement in code flash
constexpr uint32_t APP_ADDRESS = 0x00014000;
constexpr uint32_t APP_MAX_SIZE = 0x0002C000;

// signed image header, placed right after the vector table inside the app image
constexpr uint32_t APP_HEADER_OFFSET = 0x200;
constexpr uint32_t APP_HEADER_SIZE = 0x100;

// ram bounds
constexpr uint32_t RAM_START = 0x20000000;
constexpr uint32_t RAM_END = 0x20008000;
