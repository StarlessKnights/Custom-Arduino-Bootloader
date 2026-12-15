#include <Arduino.h>
#include "boot_flag.hpp"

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

  bootMode == BootMode::UpdateMode ? Serial.println("Boot mode: Update Mode") : Serial.println("Boot mode: Normal Boot");
}

void loop()
{
}