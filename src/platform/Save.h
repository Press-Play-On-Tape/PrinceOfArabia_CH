#pragma once

// -----------------------------------------------------------------------------
//  The saved game and the sound setting, in pages of the CH32X035's flash
//  directly below the bootloader's metadata page (0xF700).
//
//  The Arduboy kept the game's Cookie (the whole game: level, prince, guards)
//  in the FX chip's save block and the sound setting in EEPROM. CHGame's own
//  save:: holds 244 bytes, too few for the Cookie, so this keeps one record
//  of up to SavePages pages: u32 "POAs", u16 size, u8 flags, u8 0, the data,
//  then a CRC-32. The program must end below the pages (scripts/build.sh
//  checks), or nothing is saved.
// -----------------------------------------------------------------------------

#include <stdint.h>
#include <stddef.h>

namespace CHSave {

    constexpr uint32_t PageSize  = 256;
    constexpr uint32_t Pages     = 4;
    constexpr uint32_t Top       = 0xF700;
    constexpr uint32_t Base      = Top - Pages * PageSize;     // 0xF300
    constexpr uint32_t Overhead  = 8 + 4;                       // header and CRC
    constexpr uint32_t MaxData   = Pages * PageSize - Overhead;

    bool available();                   // false: the program reaches into the pages

    bool loadGame(uint8_t *data, size_t size);
    void saveGame(const uint8_t *data, size_t size);

    bool soundOn();                     // on, unless it was turned off
    void setSoundOn(bool on);

}
