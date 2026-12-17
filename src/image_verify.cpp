#include "image_verify.hpp"
#include <string.h>
#include "app_header.hpp"
#include "app_layout.hpp"
#include "monocypher-ed25519.h"

VerifyResult verifyImage(const uint8_t* image, uint32_t maxLen, const uint8_t publicKey[32]) {
  AppHeader hdr;
  memcpy(&hdr, image + APP_HEADER_OFFSET, sizeof(hdr));

  if (hdr.magic != APP_HEADER_MAGIC)
    return VerifyResult::BadMagic;

  if (hdr.format != APP_HEADER_FORMAT)
    return VerifyResult::BadFormat;

  if (hdr.length < APP_HEADER_OFFSET + APP_HEADER_SIZE || hdr.length > maxLen)
    return VerifyResult::BadLength;

  // hash everything except the header block
  uint8_t hash[64];
  crypto_sha512_ctx ctx;
  crypto_sha512_init(&ctx);
  crypto_sha512_update(&ctx, image, APP_HEADER_OFFSET);
  crypto_sha512_update(&ctx, image + APP_HEADER_OFFSET + APP_HEADER_SIZE,
                       hdr.length - (APP_HEADER_OFFSET + APP_HEADER_SIZE));
  crypto_sha512_final(&ctx, hash);

  if (crypto_verify64(hash, hdr.hash) != 0)
    return VerifyResult::HashMismatch;

  // the signature covers the hash, length and version
  if (crypto_ed25519_check(hdr.signature, publicKey, reinterpret_cast<const uint8_t*>(&hdr), APP_HEADER_SIGNED_SIZE) !=
      0)
    return VerifyResult::BadSignature;

  return VerifyResult::Ok;
}

const char* verifyResultText(VerifyResult r) {
  switch (r) {
    case VerifyResult::Ok:
      return "ok";
    case VerifyResult::BadMagic:
      return "no signature header";
    case VerifyResult::BadFormat:
      return "unsupported header format";
    case VerifyResult::BadLength:
      return "image length out of range";
    case VerifyResult::HashMismatch:
      return "image hash mismatch";
    case VerifyResult::BadSignature:
      return "bad signature";
  }
  return "unknown";
}
