#pragma once

// -----------------------------------------------------------------------------
//  ArduboyFX, as Prince of Arabia uses it, on CHGame (see CHPlatform.h): the
//  FX data is sdcard/POA.DAT (FXData.h); saves go to flash (Save.cpp).
// -----------------------------------------------------------------------------

#include "CHPlatform.h"
#include "FXData.h"
#include <stddef.h>

// drawBitmap()'s modes and drawFrame()'s flags, as ArduboyFX has them.
constexpr uint8_t dbmNormal     = 0x00;
constexpr uint8_t dbmOverwrite  = 0x00;
constexpr uint8_t dbmWhite      = 0x01;
constexpr uint8_t dbmInvert     = 0x02;
constexpr uint8_t dbmReverse    = 0x08;
constexpr uint8_t dbmBlack      = 0x0D;
constexpr uint8_t dbmMasked     = 0x10;
constexpr uint8_t dbmEndFrame   = 0x40;
constexpr uint8_t dbmLastFrame  = 0x80;

#ifndef CLEAR_BUFFER
    #define CLEAR_BUFFER true
#endif

namespace FX {

    // Finds sdcard/POA.DAT; until it is there, says so and tries again every second.
    void begin(uint16_t dataPage = 0, uint16_t savePage = 0);

    inline void enableOLED()                    { }
    inline void disableOLED()                   { }

    // The end of a frame: send it to the panel (the next frame starts clear).
    void display(bool clear = true);

    inline void seekData(uint24_t address)      { FXData::seek(address); }
    inline void seekDataArray(uint24_t address, uint8_t index, uint8_t offset, uint8_t elementSize) {
        FXData::seek(address + (elementSize ? (uint32_t)index * elementSize + offset : (uint32_t)index * 256 + offset));
    }

    inline uint8_t readPendingUInt8()           { return FXData::next(); }
    inline uint8_t readEnd()                    { return FXData::next(); }
    uint16_t readPendingUInt16();
    inline uint16_t readPendingLastUInt16()     { return readPendingUInt16(); }
    uint24_t readPendingUInt24();
    inline uint24_t readPendingLastUInt24()     { return readPendingUInt24(); }
    uint32_t readPendingUInt32();
    inline uint32_t readPendingLastUInt32()     { return readPendingUInt32(); }
    void readBytes(uint8_t *buffer, size_t length);
    inline void readBytesEnd(uint8_t *buffer, size_t length) { readBytes(buffer, length); }
    inline void readDataBytes(uint24_t address, uint8_t *buffer, size_t length) { seekData(address); readBytes(buffer, length); }

    uint8_t readIndexedUInt8(uint24_t address, uint8_t index);
    uint16_t readIndexedUInt16(uint24_t address, uint8_t index);
    uint24_t readIndexedUInt24(uint24_t address, uint8_t index);
    uint32_t readIndexedUInt32(uint24_t address, uint8_t index);

    // A picture's frame (from the origin, inside the clip of CH's layout).
    inline void drawBitmap(int16_t x, int16_t y, uint24_t address, uint8_t frame, uint8_t mode) {
        FXData::drawPicture(x, y, address, frame, mode);
    }

    // Frame lists (the cut scenes): each entry x, y (int16), picture (uint24),
    // frame, mode; dbmEndFrame ends a frame, dbmLastFrame the list.
    void setFrame(uint24_t frame, uint8_t repeat);
    uint8_t drawFrame();
    uint24_t drawFrame(uint24_t address);

    // The saved game (Save.cpp).
    uint8_t loadGameState(uint8_t *gameState, size_t size);
    void saveGameState(const uint8_t *gameState, size_t size);

    template <class T> uint8_t loadGameState(T &object) { return loadGameState(reinterpret_cast<uint8_t *>(&object), sizeof(object)); }
    template <class T> void saveGameState(const T &object) { saveGameState(reinterpret_cast<const uint8_t *>(&object), sizeof(object)); }

}
