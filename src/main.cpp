#include <Arduino.h>
#include "boot_flag.hpp"
#include "parser.hpp"
#include "update.hpp"

BootMode bootMode;
Parser parser;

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
  }

  // Parser initialization
  Serial.println("Initializing parser...");
  parser = Parser();
}

void loop()
{
  if (Serial.available())
  {
    String input = Serial.readStringUntil('\n');
    input.trim(); // Remove any leading/trailing whitespace

    Serial.print("Received command: ");
    Serial.println(input);

    CommandType command = parser.ParseCommand(input.c_str());

    switch (command)
    {
    case CommandType::Update:
      Serial.println("Executing update command...");
      SetBootFlag(BootMode::UpdateMode);
      Serial.println("Update flag set. Resetting...");

      __NVIC_SystemReset();

      break;

    case CommandType::Reset:
      Serial.println("Executing reset command...");

      __NVIC_SystemReset();

      break;

    case CommandType::Unknown:
    default:
      Serial.println("Unknown command received.");
      break;
    }
  }
}