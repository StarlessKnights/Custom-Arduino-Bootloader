#include "image_check.hpp"
#include "app_layout.hpp"

uint32_t crc32Compute(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
        {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }

    return ~crc;
}

bool appVectorsValid()
{
    const volatile uint32_t *vt = reinterpret_cast<const volatile uint32_t *>(APP_ADDRESS);
    uint32_t sp = vt[0];
    uint32_t reset = vt[1];

    if ((sp & 3u) != 0 || sp <= RAM_START || sp > RAM_END)
        return false;

    if ((reset & 1u) == 0)
        return false;

    uint32_t target = reset & ~1u;
    return target >= APP_ADDRESS && target < APP_ADDRESS + APP_MAX_SIZE;
}
