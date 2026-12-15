#include "update.hpp"
#include "boot_flag.hpp"

uint8_t updateFirmware()
{
    // clear the update flag in EEPROM
    SetBootFlag(BootMode::NormalBoot);

    // TODO: finish this
    return 0;
}