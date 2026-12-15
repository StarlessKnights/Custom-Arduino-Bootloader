#include <Arduino.h>
#include "boot_flag.hpp"
#include "update.hpp"

using AppEntry = void (*)();

constexpr uint32_t APP_ADDRESS = 0x00010000;

[[noreturn]] void handoffToApplication()
{
  __disable_irq();

  AppEntry app = reinterpret_cast<AppEntry>(APP_ADDRESS | 1u);

  app();

  while (true)
  {
    __NOP();
  }
}

BootMode bootMode;

void setup()
{
  // Serial port initialization
  Serial.begin(9600);

  // Initial boot
  Serial.println("Starting boot sequence...");

  // Initial boot flag check
  Serial.println("Checking boot flag...");
  bootMode = CheckBootFlag();

  if (bootMode == BootMode::UpdateMode)
  {
    Serial.println("Booting into update mode...");
    // Call the update function
    uint8_t result = updateFirmware();
    if (result == 0)
    {
      Serial.println("Firmware update completed successfully.");
    }
    else
    {
      Serial.print("Firmware update failed with error code: ");
      Serial.println(result);
    }
  }
  else
  {
    Serial.println("Normal boot mode detected.");
    handoffToApplication();
  }
}

void loop()
{
}