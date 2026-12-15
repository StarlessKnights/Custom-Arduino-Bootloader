#include <Arduino.h>
#include "boot_flag.hpp"
#include "update.hpp"

constexpr uint32_t APP_ADDRESS = 0x00010000;

extern "C" [[noreturn]] void launch_application(uint32_t vector_table_address);
[[noreturn]] void handoffToApplication()
{
  // disable interrupts
  __disable_irq();

  // pause systick
  SysTick->CTRL = 0;
  SysTick->LOAD = 0;
  SysTick->VAL = 0;

  // clear exceptions
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk |
              SCB_ICSR_PENDSVCLR_Msk;

  // disable configurable interrupts
  constexpr uint32_t nvicWords = sizeof(NVIC->ICER) / sizeof(NVIC->ICER[0]);

  for (uint32_t i = 0; i < nvicWords; i++)
  {
    NVIC->ICER[i] = 0xFFFFFFFFu;
    NVIC->ICPR[i] = 0xFFFFFFFFu;
  }

  // point to the applications vector table
  SCB->VTOR = APP_ADDRESS;

  // apply
  __DSB();
  __ISB();

  launch_application(APP_ADDRESS);

  __builtin_unreachable();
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