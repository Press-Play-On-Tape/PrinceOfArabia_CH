#pragma once

// -----------------------------------------------------------------------------
//  sdcard/POA.DAT: everything the Arduboy kept on its FX chip.
//
//  scripts/make_data.py builds it from fxdata/fxdata.txt and art/ (its
//  docstring has the format). An FX address is an offset in the file.
//
//  The card shares the panel's SPI bus, so it is only read between gfx_wait()
//  and the next flush: the game runs all of a frame there (CH::nextFrame()
//  to CH::display()). A block takes 1 - 1.5 ms to read, so three caches keep
//  the reads few:
//
//  - Data: the last few blocks the game's reads (levels, movement tables, cut
//    scenes) touched, in RAM. Each frame reads the same tables.
//  - Pictures: each picture frame, once read, is kept whole in a RAM arena,
//    keyed by picture and frame. When it is full, the frames not drawn in the
//    last two frames make room (then those not drawn in this one). A frame
//    too big for it is drawn straight from the card.
//  - Blocks of picture bytes being read: two, in CHGfx's flush buffer (free
//    until the flush).
// -----------------------------------------------------------------------------

#include <stdint.h>

namespace FXData {

    enum class Status : uint8_t {
        OK,
        NoCard,         // no card, or not one CHSd can read (FAT16 / FAT32)
        NoFile,         // no POA.DAT in the top folder or in SDCARD/ (or in too many pieces)
        WrongFile,      // a POA.DAT from another build of the game
        ReadError,      // the card stopped answering
    };

    // Finds the file and checks it is this build's; empties the caches.
    Status begin();
    Status status();
    int8_t detail();                    // CHSd's error behind the status (fat::Err), or 1 / 2 for WrongFile

    // Each frame, after gfx_wait(): the flush has used the picture blocks' buffer.
    void newFrame();

    // The read cursor (FX::seekData() and the readPending...() calls).
    void seek(uint32_t address);
    uint8_t next();

    // A picture's frame, at (x, y) from the origin, inside the clip (CH::).
    // mode: the Arduboy's dbm... (dbmReverse, dbmWhite and dbmBlack recolour).
    void drawPicture(int16_t x, int16_t y, uint32_t address, uint8_t frame, uint8_t mode);


    // How many blocks have been read from the card (for the host test).
    uint32_t blocksRead();

}
