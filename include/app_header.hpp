#pragma once
#include <stddef.h>
#include <stdint.h>
#include "app_layout.hpp"

// signed image header
// stored at APP_ADDRESS + APP_HEADER_OFFSET
//
// hash = sha512 over the whole image, skipping the header block
// signature = ed25519 over the header block (magic, format, version, length and hash)
constexpr uint32_t APP_HEADER_MAGIC = 0x31474953;  // "SIG1" little endian cuz the CPU is little endian
constexpr uint32_t APP_HEADER_FORMAT = 1;

struct AppHeader {
  uint32_t magic;
  uint32_t format;
  uint32_t version;
  uint32_t length;  // total image length w/ header, in bytes
  uint8_t hash[64];
  uint8_t signature[64];
};

constexpr size_t APP_HEADER_SIGNED_SIZE = offsetof(AppHeader, signature);

static_assert(sizeof(AppHeader) == 144, "unexpected AppHeader padding");
static_assert(APP_HEADER_SIGNED_SIZE == 80, "unexpected AppHeader layout");
static_assert(sizeof(AppHeader) <= APP_HEADER_SIZE, "AppHeader does not fit its block");
