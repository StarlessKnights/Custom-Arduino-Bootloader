#include "boot_flag.hpp"
#include <EEPROM.h>

BootMode CheckBootFlag()
{
    // Read the boot flag from EEPROM
    uint32_t bootFlag = 0;
    EEPROM.get(UPDATE_FLAG_ADDR, bootFlag);

    // Check the boot flag value
    if (bootFlag == MAGIC_UPDATE_MODE)
    {
        return BootMode::UpdateMode;
    }
    else
    {
        return BootMode::NormalBoot;
    }
}

uint8_t SetBootFlag(BootMode mode)
{
    uint32_t expected =
        (mode == BootMode::UpdateMode)
            ? MAGIC_UPDATE_MODE
            : MAGIC_NORMAL_BOOT;

    EEPROM.put(UPDATE_FLAG_ADDR, expected);

    uint32_t actual = 0;
    EEPROM.get(UPDATE_FLAG_ADDR, actual);

    return (actual == expected) ? 0 : 1;
}