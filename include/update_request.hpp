#pragma once
#include <stdint.h>

// update request addr is present in ram
constexpr uint32_t MAGIC_UPDATE_REQUEST = 0xB007F1A9;
constexpr uint32_t UPDATE_REQUEST_ADDR = 0x20004000;

#define UPDATE_REQUEST (*reinterpret_cast<volatile uint32_t*>(UPDATE_REQUEST_ADDR))
