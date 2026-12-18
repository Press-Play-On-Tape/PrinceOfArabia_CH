#pragma once
// Host stand-in for CHSd's card driver: the card is sdcard/ (host.cpp).
#include <stdint.h>
namespace sd {
    bool init();
    typedef void (*BlockFn)(const uint8_t *block, void *ctx);
    bool stream(uint32_t lba, uint32_t n, uint8_t *buf0, uint8_t *buf1, BlockFn fn, void *ctx);
}
