#pragma once
#include <stdint.h>

// user application placement in code flash
constexpr uint32_t APP_ADDRESS = 0x00010000;
constexpr uint32_t APP_MAX_SIZE = 0x00030000;

// ram bounds
constexpr uint32_t RAM_START = 0x20000000;
constexpr uint32_t RAM_END = 0x20008000;
