#include "Save.h"
#include "ArduboyFX.h"
#include <CHGame.h>
#include <string.h>

namespace CHSave {

    constexpr uint32_t Magic = save::magic("POAs");

    enum : uint8_t { SoundOff = 1, HasGame = 2 };

    struct Header {
        uint32_t magic;
        uint16_t size;
        uint8_t flags;
        uint8_t reserved;
    };

    static uint32_t crcUpdate(uint32_t c, const uint8_t *p, uint32_t n) {

        while (n--) {
            c ^= *p++;
            for (uint8_t k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
        }

        return c;

    }

    static constexpr uint32_t crcAt(uint32_t size) { return (sizeof(Header) + size + 3) & ~3u; }


    // -------------------------------------------------------------------------
    //  The pages: real flash on the board, RAM on the host.

#if defined(__riscv) && !defined(CHSIM)

    extern "C" uint32_t _data_lma, _data_vma, _edata;

    static uint32_t imageEnd() {
        return (uint32_t)&_data_lma + ((uint32_t)&_edata - (uint32_t)&_data_vma);
    }

    bool available() { return imageEnd() <= Base; }

    static const uint8_t *pages() { return reinterpret_cast<const uint8_t *>(Base); }

    #define CR_STRT     0x00000040u
    #define CR_FLOCK    0x00008000u
    #define CR_PAGE_PG  0x00010000u
    #define CR_PAGE_ER  0x00020000u
    #define CR_BUF_LOAD 0x00040000u
    #define CR_BUF_RST  0x00080000u
    #define SR_BSY      0x00000001u
    #define PROG(a)     ((a) + 0x08000000u)

    // CHGame's save module's sequence. It runs from SRAM with interrupts off:
    // the vector table is in flash.
    RAMFUNC(poaSave) static void pageWrite(uint32_t addr, const uint32_t *w) {

        uint32_t irq;
        __asm volatile("csrr %0, 0x800" : "=r"(irq));
        __asm volatile("csrw 0x800, %0" : : "r"(irq & ~0x88u));

        FLASH->KEYR = 0x45670123u; FLASH->KEYR = 0xCDEF89ABu;
        FLASH->MODEKEYR = 0x45670123u; FLASH->MODEKEYR = 0xCDEF89ABu;

        FLASH->CTLR |= CR_PAGE_ER;
        FLASH->ADDR = PROG(addr);
        FLASH->CTLR |= CR_STRT;
        while (FLASH->STATR & SR_BSY) {}
        FLASH->CTLR &= ~CR_PAGE_ER;

        FLASH->CTLR |= CR_PAGE_PG;
        FLASH->CTLR |= CR_BUF_RST;
        while (FLASH->STATR & SR_BSY) {}
        FLASH->CTLR &= ~CR_PAGE_PG;

        for (uint32_t i = 0; i < PageSize / 4; i++) {
            FLASH->CTLR |= CR_PAGE_PG;
            *(volatile uint32_t *)(PROG(addr) + i * 4) = w[i];
            FLASH->CTLR |= CR_BUF_LOAD;
            while (FLASH->STATR & SR_BSY) {}
            FLASH->CTLR &= ~CR_PAGE_PG;
        }

        FLASH->CTLR |= CR_PAGE_PG;
        FLASH->ADDR = PROG(addr);
        FLASH->CTLR |= CR_STRT;
        while (FLASH->STATR & SR_BSY) {}
        FLASH->CTLR &= ~CR_PAGE_PG;
        FLASH->CTLR |= CR_FLOCK;

        __asm volatile("csrw 0x800, %0" : : "r"(irq));

    }

#else

    static uint8_t hostPages[Pages * PageSize];
    bool available() { return true; }
    static const uint8_t *pages() { return hostPages; }
    static void pageWrite(uint32_t addr, const uint32_t *w) { memcpy(hostPages + (addr - Base), w, PageSize); }

#endif


    // -------------------------------------------------------------------------

    static const Header *valid() {

        if (!available()) return nullptr;

        const Header *h = reinterpret_cast<const Header *>(pages());
        if (h->magic != Magic || h->size > MaxData) return nullptr;

        const uint32_t at = crcAt(h->size);
        uint32_t crc;
        memcpy(&crc, pages() + at, 4);
        return crc == ~crcUpdate(0xFFFFFFFFu, pages(), at) ? h : nullptr;

    }

    // Writes the record: `data` (or, if nullptr, the data saved now) and the flags.
    static void write(const uint8_t *data, uint16_t size, uint8_t flags) {

        if (!available() || size > MaxData) return;

        const Header header = { Magic, size, flags, 0 };
        const uint32_t at = crcAt(size);
        const uint32_t total = at + 4;
        const uint8_t *old = pages() + sizeof(Header);

        auto byteAt = [&](uint32_t o) -> uint8_t {
            if (o < sizeof(Header)) return reinterpret_cast<const uint8_t *>(&header)[o];
            if (o < sizeof(Header) + size) return data ? data[o - sizeof(Header)] : old[o - sizeof(Header)];
            return 0;
        };

        uint32_t crc = 0xFFFFFFFFu;
        for (uint32_t o = 0; o < at; o++) {
            const uint8_t b = byteAt(o);
            crc = crcUpdate(crc, &b, 1);
        }
        crc = ~crc;

        // Each page is built in CHGfx's flush buffer, free until the flush;
        // a page's old bytes are read before it is erased.

        uint8_t *buf = gfx_chunkScratch();

        for (uint32_t page = 0; page * PageSize < total; page++) {

            for (uint32_t i = 0; i < PageSize; i++) {
                const uint32_t o = page * PageSize + i;
                buf[i] = (o >= at && o < total) ? (uint8_t)(crc >> ((o - at) * 8)) : byteAt(o);
            }

            pageWrite(Base + page * PageSize, reinterpret_cast<const uint32_t *>(buf));

        }

        FXData::newFrame();             // the picture blocks in the flush buffer are gone

    }

    bool loadGame(uint8_t *data, size_t size) {

        const Header *h = valid();
        if (!h || !(h->flags & HasGame) || h->size != size) return false;

        memcpy(data, pages() + sizeof(Header), size);
        return true;

    }

    void saveGame(const uint8_t *data, size_t size) {

        write(data, size, HasGame | (soundOn() ? 0 : SoundOff));

    }

    bool soundOn() {

        const Header *h = valid();
        return !h || !(h->flags & SoundOff);

    }

    void setSoundOn(bool on) {

        if (on == soundOn()) return;

        const Header *h = valid();
        const uint8_t game = h ? (h->flags & HasGame) : 0;
        write(nullptr, game ? h->size : 0, game | (on ? 0 : SoundOff));

    }

}


// The FX save calls.

uint8_t FX::loadGameState(uint8_t *gameState, size_t size) {

    return CHSave::loadGame(gameState, size);

}

void FX::saveGameState(const uint8_t *gameState, size_t size) {

    CHSave::saveGame(gameState, size);

}
