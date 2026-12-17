#include "image_check.hpp"
#include "app_layout.hpp"

#if !__has_include("signing_pubkey.hpp")
#error "include/signing_pubkey.hpp is missing, run tools/gen_signing_key.py first"
#endif
#include "signing_pubkey.hpp"

bool appVectorsValid() {
  const volatile uint32_t* vt = reinterpret_cast<const volatile uint32_t*>(APP_ADDRESS);
  uint32_t sp = vt[0];
  uint32_t reset = vt[1];

  if ((sp & 3u) != 0 || sp <= RAM_START || sp > RAM_END)
    return false;

  if ((reset & 1u) == 0)
    return false;

  uint32_t target = reset & ~1u;
  return target >= APP_ADDRESS && target < APP_ADDRESS + APP_MAX_SIZE;
}

// verification needs ~1.6 KB of stack and the firmware only allows 1 KB.
// this runs verification on a separate stack to avoid stack overflow.
extern "C" uint32_t call_on_stack(void* arg, uint32_t (*fn)(void*), void* stackTop);

// byte aligned for sha512 and ed25519, which require 64-byte alignment. 8-byte alignment is enough for the stack
// pointer.
alignas(8) static uint8_t g_verifyStack[3072];

static uint32_t verifyOnStack(void*) {
  return static_cast<uint32_t>(
      verifyImage(reinterpret_cast<const uint8_t*>(APP_ADDRESS), APP_MAX_SIZE, SIGNING_PUBKEY));
}

VerifyResult appImageVerify() {
  return static_cast<VerifyResult>(call_on_stack(nullptr, verifyOnStack, g_verifyStack + sizeof(g_verifyStack)));
}
