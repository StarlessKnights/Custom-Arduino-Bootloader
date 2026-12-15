#pragma once
#include <stdint.h>

// define eeprom address near end of memory
constexpr uint32_t EEPROM_SIZE = 8192;
constexpr uint32_t UPDATE_FLAG_ADDR = EEPROM_SIZE - sizeof(uint32_t);

static_assert(UPDATE_FLAG_ADDR + sizeof(uint32_t) <= EEPROM_SIZE);

// magic numbers to indicate boot mode
constexpr uint32_t MAGIC_UPDATE_MODE = 0x55AA1234;
constexpr uint32_t MAGIC_NORMAL_BOOT = 0x00000000;

enum class BootMode : uint8_t
{
    NormalBoot = 0,
    UpdateMode = 1
};

// helper functions
BootMode CheckBootFlag();
uint8_t SetBootFlag(BootMode mode);