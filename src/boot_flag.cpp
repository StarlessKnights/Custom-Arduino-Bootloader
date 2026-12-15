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
    uint32_t bootFlag = (mode == BootMode::UpdateMode) ? MAGIC_UPDATE_MODE : MAGIC_NORMAL_BOOT;

    // Write the boot flag to EEPROM
    EEPROM.put(UPDATE_FLAG_ADDR, bootFlag);

    return 0; // Return 0 to indicate success
}
