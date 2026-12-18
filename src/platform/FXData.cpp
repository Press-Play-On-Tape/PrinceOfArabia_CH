#include "FXData.h"
#include "CHPlatform.h"
#include "../../fxdata/fxdata.h"
#include "Tables.h"

#include <CHGfx.h>
#include <Fat.h>
#include <SdSpi.h>
#include <string.h>

// The RAM given to the caches (scripts/build.sh reports what is left).
#ifndef POA_DATA_BLOCKS
#define POA_DATA_BLOCKS 2
#endif
#ifndef POA_ARENA_SIZE
#define POA_ARENA_SIZE 3840
#endif
#ifndef POA_ARENA_ENTRIES
#define POA_ARENA_ENTRIES 72
#endif

#ifdef HOST_TEST
extern long hostDataReads, hostPictureReads;          // scripts/host_test counts the reads
#endif

namespace FXData {

    constexpr uint16_t BLOCK = 512;
    constexpr uint32_t NONE = 0xFFFFFFFFu;
    constexpr uint8_t RUNS = 8;

    static fat::Run runs[RUNS];
    static uint8_t nRuns = 0;
    static Status state = Status::NoCard;
    static int8_t why = 0;
    static uint8_t frameNo = 0;
    static uint32_t reads = 0;

    static bool readBlock(uint32_t k, uint8_t *dst) {

        if (state == Status::OK) {

            reads++;
            if (fat::read(runs, nRuns, k, dst)) return true;

            // The card may have been knocked: start it again and try once more.

            if (sd::init() && fat::read(runs, nRuns, k, dst)) return true;
            state = Status::ReadError;

        }

        memset(dst, 0, BLOCK);
        return false;

    }


    // -------------------------------------------------------------------------
    //  Data blocks, in RAM, least recently used out first.

    alignas(4) static uint8_t dataBlock[POA_DATA_BLOCKS][BLOCK];
    static uint32_t dataTag[POA_DATA_BLOCKS];
    static uint32_t dataUsed[POA_DATA_BLOCKS];
    static uint32_t useClock = 0;

    static const uint8_t *data(uint32_t k) {

        uint8_t oldest = 0;

        for (uint8_t i = 0; i < POA_DATA_BLOCKS; i++) {

            if (dataTag[i] == k) {
                dataUsed[i] = ++useClock;
                return dataBlock[i];
            }

            if (dataUsed[i] < dataUsed[oldest]) oldest = i;

        }

        #ifdef HOST_TEST
            ::hostDataReads++;
        #endif
        dataTag[oldest] = readBlock(k, dataBlock[oldest]) ? k : NONE;
        dataUsed[oldest] = ++useClock;
        return dataBlock[oldest];

    }


    // -------------------------------------------------------------------------
    //  The read cursor.

    static uint32_t pos = 0;
    static uint32_t curBlock = NONE;
    static const uint8_t *cur = nullptr;

    void seek(uint32_t address) {

        pos = address;

    }

    uint8_t next() {

        // The tables read every frame are in flash (Tables.h).
        if (pos - Tables::First < Tables::Size) return Tables::Bytes[pos++ - Tables::First];

        const uint32_t b = pos / BLOCK;

        if (b != curBlock) {
            cur = data(b);
            curBlock = b;
        }

        return cur[pos++ % BLOCK];

    }

    static uint32_t nextU32LE() {

        uint32_t v = next();
        v |= (uint32_t)next() << 8;
        v |= (uint32_t)next() << 16;
        return v | (uint32_t)next() << 24;

    }


    // -------------------------------------------------------------------------
    //  Picture bytes: two blocks in CHGfx's flush buffer, for this frame only.

    static uint32_t scratchTag[2] = { NONE, NONE };
    static uint8_t scratchNext = 0;

    static const uint8_t *pictureBlock(uint32_t k) {

        uint8_t *buf = gfx_chunkScratch();

        if (scratchTag[0] == k) return buf;
        if (scratchTag[1] == k) return buf + BLOCK;

        for (uint8_t i = 0; i < POA_DATA_BLOCKS; i++) {
            if (dataTag[i] == k) return dataBlock[i];
        }

        #ifdef HOST_TEST
            ::hostPictureReads++;
        #endif
        const uint8_t s = scratchNext;
        scratchNext ^= 1;
        scratchTag[s] = readBlock(k, buf + s * BLOCK) ? k : NONE;
        return buf + s * BLOCK;

    }

    struct Reader {

        uint32_t at;

        void read(uint8_t *dst, uint16_t n) {

            while (n) {
                const uint8_t *b = pictureBlock(at / BLOCK);
                uint16_t o = at % BLOCK;
                uint16_t k = BLOCK - o < n ? BLOCK - o : n;
                memcpy(dst, b + o, k);
                dst += k;
                at += k;
                n -= k;
            }

        }

    };


    // -------------------------------------------------------------------------
    //  The picture cache: whole frame records in a RAM arena, in the order
    //  they were added, keyed by (picture << 8 | frame).

    constexpr uint8_t ENTRIES = POA_ARENA_ENTRIES;
    alignas(4) static uint8_t arena[POA_ARENA_SIZE];
    static uint32_t entryKey[ENTRIES];
    static uint16_t entryAt[ENTRIES];
    static uint16_t entryLen[ENTRIES];
    static uint8_t entryFrame[ENTRIES];                     // the frame it was last drawn in
    static uint8_t entries = 0;
    static uint16_t top = 0;

    // Keeps the pictures drawn in the last `frames` frames, moved down to
    // the arena's start.

    static void keepRecent(uint8_t frames) {

        uint8_t n = 0;
        uint16_t at = 0;

        for (uint8_t i = 0; i < entries; i++) {

            if ((uint8_t)(frameNo - entryFrame[i]) >= frames) continue;

            if (entryAt[i] != at) memmove(arena + at, arena + entryAt[i], entryLen[i]);

            entryKey[n] = entryKey[i];
            entryAt[n] = at;
            entryLen[n] = entryLen[i];
            entryFrame[n] = entryFrame[i];
            at += entryLen[i];
            n++;

        }

        entries = n;
        top = at;

    }

    static uint8_t *allocate(uint32_t key, uint16_t len) {

        len = (len + 3) & ~3u;
        if (len > POA_ARENA_SIZE) return nullptr;

        // Full: let go of what the last two frames did not draw. If that is
        // not enough, the picture is not kept (it is read from the card as it
        // is drawn): what is kept stays, so a screen that needs a little more
        // than the arena reads only the rest each frame, not all of it.

        if (entries == ENTRIES || top + len > POA_ARENA_SIZE) keepRecent(2);

        if (entries == ENTRIES || top + len > POA_ARENA_SIZE) return nullptr;

        entryKey[entries] = key;
        entryAt[entries] = top;
        entryLen[entries] = len;
        entryFrame[entries] = frameNo;
        entries++;

        uint8_t *p = arena + top;
        top += len;
        return p;

    }


    // -------------------------------------------------------------------------
    //  Drawing a frame record: x, y (its place in the frame), w, h, format,
    //  four colours (2 bits a pixel), bytes a row; then the rows.

    enum : uint8_t { RX, RY, RW, RH, RFMT, RPAL01, RPAL23, RROW, RHEAD };

    struct Blit {
        int16_t sx, sy;                     // the record's top left on the screen
        int16_t i0, i1;                     // the columns drawn, from the record's left
        uint8_t fmt;
        uint8_t pal[4];                     // 2 bits a pixel: the colours
        const uint8_t *remap;               // nullptr, or a colour for each colour (15: not drawn)
        uint8_t pairs[16], keep[16];        // 2 bits a pixel, x even: two pixels' byte, and what stays
    };

    // The modes that recolour (the rest draw as they are).
    static const uint8_t ReverseRemap[16] = { 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15 };
    static const uint8_t WhiteRemap[16] = { 15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    static const uint8_t BlackRemap[16] = { 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 15 };

    static const uint8_t *remapFor(uint8_t mode) {

        switch (mode & 0x0F) {
            case 0x08: return ReverseRemap;     // dbmReverse
            case 0x02: return ReverseRemap;     // dbmInvert
            case 0x01: return WhiteRemap;       // dbmWhite
            case 0x0D: return BlackRemap;       // dbmBlack
            default:   return nullptr;
        }

    }

    static inline void plot(uint8_t *row, int16_t x, uint8_t c) {

        uint8_t *p = row + (x >> 1);
        *p = (x & 1) ? (uint8_t)((*p & 0x0F) | (c << 4)) : (uint8_t)((*p & 0xF0) | c);

    }

    // One row of a record: src is the row's bytes, fb the framebuffer's row.
    RAMFUNC(poaRow) static void blitRow(const Blit &b, const uint8_t *src, uint8_t *fb) {

        int16_t i = b.i0;
        const int16_t end = b.i1;

        if (b.fmt == 2) {

            // Two pixels a step when they land on a framebuffer byte.

            if (!((b.sx + i) & 1) && !(i & 1) && !b.remap) {

                uint8_t *d = fb + ((b.sx + i) >> 1);

                for (; i + 1 < end; i += 2, d++) {
                    const uint8_t two = (src[i >> 2] >> ((i & 2) << 1)) & 0x0F;
                    *d = (*d & b.keep[two]) | b.pairs[two];
                }

            }

            for (; i < end; i++) {
                uint8_t c = b.pal[(src[i >> 2] >> ((i & 3) << 1)) & 3];
                if (b.remap) c = b.remap[c];
                if (c != 15) plot(fb, b.sx + i, c);
            }

        }
        else {

            if (!((b.sx + i) & 1) && !(i & 1) && !b.remap) {

                uint8_t *d = fb + ((b.sx + i) >> 1);

                for (; i + 1 < end; i += 2, d++) {

                    const uint8_t two = src[i >> 1];

                    if ((two & 0x0F) == 0x0F) {
                        if ((two & 0xF0) != 0xF0) *d = (*d & 0x0F) | (two & 0xF0);
                    }
                    else if ((two & 0xF0) == 0xF0) {
                        *d = (*d & 0xF0) | (two & 0x0F);
                    }
                    else {
                        *d = two;
                    }

                }

            }

            for (; i < end; i++) {
                uint8_t c = (src[i >> 1] >> ((i & 1) << 2)) & 0x0F;
                if (b.remap) c = b.remap[c];
                if (c != 15) plot(fb, b.sx + i, c);
            }

        }

    }

    // Sets up a record's drawing; false if none of it is inside the clip.
    static bool prepare(Blit &b, const uint8_t *h, int16_t x, int16_t y, uint8_t mode, int16_t &r0, int16_t &r1) {

        if (h[RFMT] == 0) return false;

        b.sx = x + CH::originX + h[RX];
        b.sy = y + CH::originY + h[RY];
        b.fmt = h[RFMT];
        b.remap = remapFor(mode);

        b.i0 = CH::clipX0 > b.sx ? CH::clipX0 - b.sx : 0;
        b.i1 = CH::clipX1 < b.sx + h[RW] ? CH::clipX1 - b.sx : h[RW];
        r0 = CH::clipY0 > b.sy ? CH::clipY0 - b.sy : 0;
        r1 = CH::clipY1 < b.sy + h[RH] ? CH::clipY1 - b.sy : h[RH];

        if (b.i0 >= b.i1 || r0 >= r1) return false;

        if (b.fmt == 2) {

            b.pal[0] = h[RPAL01] & 0x0F;
            b.pal[1] = h[RPAL01] >> 4;
            b.pal[2] = h[RPAL23] & 0x0F;
            b.pal[3] = h[RPAL23] >> 4;

            for (uint8_t v = 0; v < 16; v++) {
                const uint8_t c0 = b.pal[v & 3], c1 = b.pal[v >> 2];
                b.pairs[v] = (c0 == 15 ? 0 : c0) | (c1 == 15 ? 0 : c1 << 4);
                b.keep[v] = (c0 == 15 ? 0x0F : 0) | (c1 == 15 ? 0xF0 : 0);
            }

        }

        return true;

    }

    static void blitRecord(const uint8_t *rec, int16_t x, int16_t y, uint8_t mode) {

        Blit b;
        int16_t r0, r1;

        if (!prepare(b, rec, x, y, mode, r0, r1)) return;

        const uint8_t rowBytes = rec[RROW];
        const uint8_t *src = rec + RHEAD + r0 * rowBytes;
        uint8_t *fb = gfx_fb + (b.sy + r0) * GFX_FB_STRIDE;

        for (int16_t r = r0; r < r1; r++, src += rowBytes, fb += GFX_FB_STRIDE) {
            blitRow(b, src, fb);
        }

    }

    // A record too big for the arena: a row at a time from the card.
    static void blitStream(uint32_t at, const uint8_t *head, int16_t x, int16_t y, uint8_t mode) {

        Blit b;
        int16_t r0, r1;

        if (!prepare(b, head, x, y, mode, r0, r1)) return;

        uint8_t row[GFX_W / 2];
        const uint8_t rowBytes = head[RROW];
        Reader rd = { at + RHEAD + (uint32_t)r0 * rowBytes };
        uint8_t *fb = gfx_fb + (b.sy + r0) * GFX_FB_STRIDE;

        for (int16_t r = r0; r < r1; r++, fb += GFX_FB_STRIDE) {
            rd.read(row, rowBytes);
            blitRow(b, row, fb);
        }

    }

    void drawPicture(int16_t x, int16_t y, uint32_t address, uint8_t frame, uint8_t mode) {

        if (state != Status::OK) return;

        const uint32_t key = (address << 8) | frame;

        for (uint8_t i = 0; i < entries; i++) {
            if (entryKey[i] == key) {
                entryFrame[i] = frameNo;
                blitRecord(arena + entryAt[i], x, y, mode);
                return;
            }
        }

        // Where the frame's record is: the picture's frame count, then a table.

        seek(address);
        uint16_t frames = next();
        frames |= next() << 8;
        if (frame >= frames) return;

        seek(address + 4 + 4 * (uint32_t)frame);
        const uint32_t at = nextU32LE();

        uint8_t head[RHEAD];
        Reader rd = { at };
        rd.read(head, RHEAD);

        const uint16_t len = RHEAD + head[RH] * head[RROW];
        uint8_t *dst = allocate(key, len);

        if (dst) {
            memcpy(dst, head, RHEAD);
            rd.read(dst + RHEAD, len - RHEAD);
            blitRecord(dst, x, y, mode);
        }
        else {
            blitStream(at, head, x, y, mode);
        }

    }


    // -------------------------------------------------------------------------

    void newFrame() {

        scratchTag[0] = scratchTag[1] = NONE;
        frameNo++;

    }

    Status begin() {

        entries = 0;
        top = 0;
        curBlock = NONE;
        scratchTag[0] = scratchTag[1] = NONE;

        for (uint8_t i = 0; i < POA_DATA_BLOCKS; i++) {
            dataTag[i] = NONE;
            dataUsed[i] = 0;
        }

        uint8_t *buf = gfx_chunkScratch();

        why = sd::init() ? fat::mount(buf) : fat::E_READ;

        if (why != fat::OK) {
            state = Status::NoCard;
            return state;
        }


        // In the top folder; or, if the game's sdcard folder was copied whole, in that.

        fat::File dir, f;
        int8_t n = fat::find("POA     DAT", f, buf);

        if (n == fat::E_NOTFOUND && fat::folder("SDCARD     ", dir, buf) == fat::OK) {
            n = fat::match(dir, "POA     DAT", 0, f, nullptr, buf);
        }

        if (n == fat::OK) n = fat::runs(f, runs, RUNS, buf);

        if (n <= 0) {
            why = (n == 0 ? fat::E_CHAIN : n);              // (0 runs: an empty file)
            nRuns = 0;
            state = Status::NoFile;
            return state;
        }

        nRuns = n;


        // Block 0: "POA1", then the signature scripts/make_data.py gave this build.

        if (!fat::read(runs, nRuns, 0, buf)) {
            why = fat::E_READ;
            state = Status::ReadError;
            return state;
        }

        uint32_t sig;
        memcpy(&sig, buf + 4, 4);

        why = memcmp(buf, "POA1", 4) != 0 ? 1 : (sig != FX_DATA_SIGNATURE ? 2 : 0);
        state = why ? Status::WrongFile : Status::OK;
        return state;

    }

    Status status() {

        return state;

    }

    int8_t detail() {

        return why;

    }

    uint32_t blocksRead() {

        return reads;

    }

}
