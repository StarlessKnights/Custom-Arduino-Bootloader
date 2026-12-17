#include <Arduino.h>
#include "boot_flag.hpp"
#include "update.hpp"
#include "app_layout.hpp"
#include "image_check.hpp"
#include "update_request.hpp"

extern "C" [[noreturn]]
void launch_application(uint32_t vector_table_address);
void handoffToApplication() {
  // disable interrupts
  __disable_irq();

  // pause systick
  SysTick->CTRL = 0;
  SysTick->LOAD = 0;
  SysTick->VAL = 0;

  // clear exceptions
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

  // disable configurable interrupts
  constexpr uint32_t nvicWords = sizeof(NVIC->ICER) / sizeof(NVIC->ICER[0]);

  for (uint32_t i = 0; i < nvicWords; i++) {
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

void setup() {
  // Serial port initialization
  Serial.begin(9600);

  // Initial boot
  Serial.println("Starting boot sequence...");

  // Host-requested update mode (debug aid)
  if (UPDATE_REQUEST == MAGIC_UPDATE_REQUEST) {
    UPDATE_REQUEST = 0;
    Serial.println("Update requested by host, setting boot flag...");
    SetBootFlag(BootMode::UpdateMode);
  }

  // Initial boot flag check
  Serial.println("Checking boot flag...");
  bootMode = CheckBootFlag();

  if (bootMode == BootMode::NormalBoot && !appVectorsValid()) {
    Serial.println("No valid application found, entering update mode...");
    bootMode = BootMode::UpdateMode;
  }

  if (bootMode == BootMode::NormalBoot) {
    Serial.println("Verifying application signature...");
    VerifyResult result = appImageVerify();

    if (result != VerifyResult::Ok) {
      Serial.print("Signature check failed (");
      Serial.print(verifyResultText(result));
      Serial.println("), entering update mode...");
      bootMode = BootMode::UpdateMode;
    }
  }

  if (bootMode == BootMode::UpdateMode) {
    Serial.println("Booting into update mode...");
    updateFirmware();  // never returns
  }

  Serial.println("Normal boot mode detected.");
  handoffToApplication();
}

void loop() {}