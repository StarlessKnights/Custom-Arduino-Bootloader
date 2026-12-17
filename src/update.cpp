#include <Arduino.h>
#include <stdlib.h>
#include <string.h>
#include "update.hpp"
#include "boot_flag.hpp"
#include "app_layout.hpp"
#include "image_check.hpp"
#include "handoff.hpp"

// format: cm <name> [args]\n -> exactly one "OK [data]" / "ERR <code> [msg]" line.
// numbers in hex
constexpr uint32_t BOOTLOADER_VERSION = 2;
constexpr size_t LINE_MAX_LEN = 96;
constexpr int MAX_TOKENS = 5;
constexpr uint32_t NVIC_IRQ_SLOTS = 32;

enum : uint8_t {
  ERR_UNKNOWN_CMD = 1,
  ERR_BAD_ARGS = 2,
  ERR_RANGE = 3,
  ERR_SIGNATURE = 4,
  ERR_VECTORS = 5,
  ERR_NOT_VALIDATED = 6,
  ERR_LINE_TOO_LONG = 7,
};

// set once the image in flash passed verification, required by boot
static bool g_validated = false;

static void replyOk(const char* data = nullptr) {
  Serial.print("OK");

  if (data) {
    Serial.print(" ");
    Serial.print(data);
  }

  Serial.println();
}

static void replyErr(uint8_t code, const char* msg) {
  Serial.print("ERR ");
  Serial.print(code);
  Serial.print(" ");
  Serial.println(msg);
}

static bool parseHex(const char* s, uint32_t& out) {
  if (!s || !*s)
    return false;

  char* end = nullptr;
  unsigned long v = strtoul(s, &end, 16);
  if (*end != '\0')
    return false;

  out = static_cast<uint32_t>(v);
  return true;
}

// disable all nvic interrupts except the serial ones
// and stop systick. PRIMASK is intentionally left clear; the real __disable_irq()
// happens in handoffToApplication().
static void quiesceInterrupts() {
  SysTick->CTRL = 0;
  SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

  for (uint32_t i = 0; i < NVIC_IRQ_SLOTS; i++) {
    uint32_t event = R_ICU->IELSR[i] & 0x1FFu;
    // Serial on the UNO R4 WiFi is UART9 (SCI9, bridged to USB by the ESP32);
    // its write path waits on the TX interrupts. AGT0 drives millis(). Masking
    // either hangs Serial mid-reply. USBFS is kept too for boards that use it.
    bool keep = event == ELC_EVENT_SCI9_RXI || event == ELC_EVENT_SCI9_TXI || event == ELC_EVENT_SCI9_TEI ||
                event == ELC_EVENT_SCI9_ERI || event == ELC_EVENT_AGT0_INT || event == ELC_EVENT_USBFS_INT ||
                event == ELC_EVENT_USBFS_RESUME || event == ELC_EVENT_USBFS_FIFO_0 || event == ELC_EVENT_USBFS_FIFO_1;
    if (keep)
      continue;

    NVIC_DisableIRQ(static_cast<IRQn_Type>(i));
    NVIC_ClearPendingIRQ(static_cast<IRQn_Type>(i));
  }

  __DSB();
  __ISB();
}

// verifies the signed image in flash. returns 0 on success, otherwise the error code
static uint8_t checkImage() {
  VerifyResult r = appImageVerify();

  if (r == VerifyResult::Ok) {
    if (!appVectorsValid()) {
      replyErr(ERR_VECTORS, "invalid vector table");
      return ERR_VECTORS;
    }

    return 0;
  }

  uint8_t code = (r == VerifyResult::BadLength) ? ERR_RANGE : ERR_SIGNATURE;
  replyErr(code, verifyResultText(r));
  return code;
}

static void cmdValidate(int argc) {
  if (argc != 1) {
    replyErr(ERR_BAD_ARGS, "usage: validate");
    return;
  }

  g_validated = false;
  if (checkImage() != 0)
    return;

  g_validated = true;
  replyOk();
}

static void cmdBoot() {
  if (!g_validated) {
    replyErr(ERR_NOT_VALIDATED, "run validate first");
    return;
  }

  // check again right before the jump
  if (checkImage() != 0) {
    g_validated = false;
    return;
  }

  if (SetBootFlag(BootMode::NormalBoot) != 0) {
    replyErr(ERR_VECTORS, "failed to clear boot flag");
    return;
  }

  replyOk();
  Serial.flush();
  handoffToApplication();
}

static void dispatch(char* line) {
  char* argv[MAX_TOKENS];
  int argc = 0;
  for (char* tok = strtok(line, " \t"); tok && argc < MAX_TOKENS; tok = strtok(nullptr, " \t"))
    argv[argc++] = tok;

  if (argc < 2 || strcmp(argv[0], "cm") != 0) {
    replyErr(ERR_UNKNOWN_CMD, "expected: cm <command>");
    return;
  }

  // shift so argv[0] is the command name
  char** args = argv + 1;
  int nargs = argc - 1;

  const char* cmd = args[0];
  if (strcmp(cmd, "ping") == 0) {
    replyOk();
  }

  else if (strcmp(cmd, "info") == 0) {
    char buf[64];
    snprintf(buf, sizeof(buf), "ver=%lu app=0x%lX max=0x%lX", static_cast<unsigned long>(BOOTLOADER_VERSION),
             static_cast<unsigned long>(APP_ADDRESS), static_cast<unsigned long>(APP_MAX_SIZE));

    replyOk(buf);
  } else if (strcmp(cmd, "disable_interrupts") == 0) {
    quiesceInterrupts();
    replyOk();
  } else if (strcmp(cmd, "validate") == 0) {
    cmdValidate(nargs);
  } else if (strcmp(cmd, "boot") == 0) {
    cmdBoot();
  } else if (strcmp(cmd, "reboot") == 0) {
    replyOk();
    Serial.flush();
    NVIC_SystemReset();
  } else {
    replyErr(ERR_UNKNOWN_CMD, "unknown command");
  }
}

void updateFirmware() {
  char line[LINE_MAX_LEN];
  size_t len = 0;
  bool overflow = false;

  while (true) {
    while (Serial.available() > 0) {
      int c = Serial.read();
      if (c == '\r' || c == '\n') {
        if (overflow) {
          replyErr(ERR_LINE_TOO_LONG, "line too long");
        } else if (len > 0) {
          line[len] = '\0';
          dispatch(line);
        }
        len = 0;
        overflow = false;
      } else if (len < LINE_MAX_LEN - 1) {
        line[len++] = static_cast<char>(c);
      } else {
        overflow = true;
      }
    }
  }
}
