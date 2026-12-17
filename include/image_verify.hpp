#pragma once
#include <stdint.h>

enum class VerifyResult : uint8_t {
  Ok = 0,
  BadMagic,
  BadFormat,
  BadLength,
  HashMismatch,
  BadSignature,
};

// verify the signed image in flash against the built-in public key
VerifyResult verifyImage(const uint8_t* image, uint32_t maxLen, const uint8_t publicKey[32]);

const char* verifyResultText(VerifyResult r);
