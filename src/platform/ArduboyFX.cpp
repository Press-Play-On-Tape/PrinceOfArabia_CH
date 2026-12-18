#include "ArduboyFX.h"

namespace FX {

    // -------------------------------------------------------------------------
    //  The card

    void begin(uint16_t, uint16_t) {

        gfx_wait();                                     // the panel and the card share the SPI bus

        while (FXData::begin() != FXData::Status::OK) {

            // Say what is wrong; try again every second (holding START still
            // goes back to the menu).

            static const char *const Problem[] = { "", "No card it can read", "No POA.DAT on it", "POA.DAT is another", "The card stopped" };
            static const char *const Problem2[] = { "", "(FAT16 or FAT32)", "(in the top folder)", "build's: copy again", "answering" };
            const uint8_t s = (uint8_t)FXData::status();
            const int8_t d = FXData::detail();
            char code[] = "Error 0 / +00";

            code[6] = '0' + s;
            code[10] = d < 0 ? '-' : '+';
            code[11] = '0' + (d < 0 ? -d : d) / 10;
            code[12] = '0' + (d < 0 ? -d : d) % 10;
            CH::message("SD CARD PROBLEM", Problem[s], Problem2[s], code);

            for (uint8_t i = 0; i < CH::FrameRate; i++) {
                while (!chgame.nextFrame()) { }
                chgame.pollButtons();
            }

        }

    }

    void display(bool) {

        CH::display();

    }


    // -------------------------------------------------------------------------
    //  Reading: numbers are big-endian, as on the FX chip.

    uint16_t readPendingUInt16() {

        uint16_t v = FXData::next() << 8;
        return v | FXData::next();

    }

    uint24_t readPendingUInt24() {

        uint24_t v = (uint24_t)readPendingUInt16() << 8;
        return v | FXData::next();

    }

    uint32_t readPendingUInt32() {

        uint32_t v = (uint32_t)readPendingUInt16() << 16;
        return v | readPendingUInt16();

    }

    void readBytes(uint8_t *buffer, size_t length) {

        while (length--) *buffer++ = FXData::next();

    }

    uint8_t readIndexedUInt8(uint24_t address, uint8_t index) {

        seekData(address + index);
        return readEnd();

    }

    uint16_t readIndexedUInt16(uint24_t address, uint8_t index) {

        seekData(address + index * 2u);
        return readPendingUInt16();

    }

    uint24_t readIndexedUInt24(uint24_t address, uint8_t index) {

        seekData(address + index * 3u);
        return readPendingUInt24();

    }

    uint32_t readIndexedUInt32(uint24_t address, uint8_t index) {

        seekData(address + index * 4u);
        return readPendingUInt32();

    }


    // -------------------------------------------------------------------------
    //  Frame lists, as ArduboyFX plays them.

    static struct {
        uint24_t start, current;
        uint8_t repeat, count;
    } frameControl;

    void setFrame(uint24_t frame, uint8_t repeat) {

        frameControl.start = frame;
        frameControl.current = frame;
        frameControl.repeat = repeat;
        frameControl.count = repeat;

    }

    uint24_t drawFrame(uint24_t address) {

        for (;;) {

            seekData(address);
            address += 2 + 2 + 3 + 1 + 1;

            const int16_t x = (int16_t)readPendingUInt16();
            const int16_t y = (int16_t)readPendingUInt16();
            const uint24_t bmp = readPendingUInt24();
            const uint8_t frame = readPendingUInt8();
            const uint8_t mode = readEnd();

            drawBitmap(x, y, bmp, frame, mode);

            if (mode & dbmEndFrame) return address;
            if (mode & dbmLastFrame) return 0;

        }

    }

    uint8_t drawFrame() {

        uint24_t frame = drawFrame(frameControl.current);
        const uint8_t moreFrames = (frame != 0) | frameControl.count;

        if (frameControl.count > 0) {
            frameControl.count--;
        }
        else {
            frameControl.count = frameControl.repeat;
            if (!moreFrames) frame = frameControl.start;
            frameControl.current = frame;
        }

        return moreFrames;

    }

}
