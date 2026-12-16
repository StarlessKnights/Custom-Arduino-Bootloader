#pragma once
#include <stdint.h>

// crc32 computation over a buffer
uint32_t crc32Compute(const uint8_t* data, uint32_t len);

bool appVectorsValid();
