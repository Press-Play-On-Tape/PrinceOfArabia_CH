#include "CHPlatform.h"
#include "FXData.h"
#include "ArduboyFX.h"
#include <string.h>

namespace CH {

    int16_t originX = 0, originY = 0;
    int16_t clipX0 = 0, clipY0 = 0, clipX1 = GFX_W, clipY1 = GFX_H;
    uint8_t clearColour = Palettes::Colour::Black;

    static Layout current = Layout::Full;
    static int16_t layoutX, layoutY, layoutClip[4];
    static bool inverted = false;
    static bool splashColours = false;

    static void stagePalette() {

        gfx_setPalette(inverted ? Palettes::Inverted : (splashColours ? Palettes::Splash : Palettes::Game), 16);

    }

    static void fillRows(int16_t y0, int16_t y1, uint8_t c) {

        memset(gfx_fb + y0 * GFX_FB_STRIDE, c | (c << 4), (y1 - y0) * GFX_FB_STRIDE);

    }

    // CHGfx's pixel, line, clear and text run from RAM (for speed): the few
    // this port draws itself are these, from flash, so that RAM goes to the
    // picture cache instead (FXData.cpp).

    void pixel(int16_t x, int16_t y, uint8_t c) {

        if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return;
        uint8_t *p = gfx_fb + y * GFX_FB_STRIDE + (x >> 1);
        *p = (x & 1) ? (*p & 0x0F) | (c << 4) : (*p & 0xF0) | c;

    }

    void hline(int16_t x, int16_t y, int16_t w, uint8_t c) {

        if (x < 0) { w += x; x = 0; }
        if (x + w > GFX_W) w = GFX_W - x;
        if (w <= 0 || y < 0 || y >= GFX_H) return;

        // Odd ends a pixel at a time, the bytes between at once.
        if (x & 1) { pixel(x++, y, c); w--; }
        if (w & 1) pixel(x + w - 1, y, c);
        memset(gfx_fb + y * GFX_FB_STRIDE + (x >> 1), c | (c << 4), w >> 1);

    }

    // CHGame's 3 x 5 font (Draw.cpp's text35()), '!' to 'z': a byte a column, bit 0 the top row.
    static const uint8_t Font[][3] = {
        {0x00,0x17,0x00},{0x03,0x00,0x03},{0x1F,0x0A,0x1F},{0x12,0x1F,0x09},{0x19,0x04,0x13},{0x0A,0x15,0x1A},{0x00,0x03,0x00},{0x00,0x0E,0x11},
        {0x11,0x0E,0x00},{0x0A,0x04,0x0A},{0x04,0x0E,0x04},{0x20,0x10,0x00},{0x04,0x04,0x04},{0x00,0x10,0x00},{0x18,0x06,0x01},{0x1F,0x11,0x1F},
        {0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x11,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},
        {0x17,0x15,0x1F},{0x0A,0x00,0x00},{0x20,0x1A,0x00},{0x04,0x0A,0x11},{0x0A,0x0A,0x0A},{0x11,0x0A,0x04},{0x02,0x29,0x06},{0x00,0x00,0x00},
        {0x1F,0x05,0x1F},{0x1F,0x15,0x1B},{0x1F,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x1F,0x11,0x1D},{0x1F,0x04,0x1F},
        {0x00,0x1F,0x00},{0x10,0x10,0x1F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x06,0x1F},{0x1F,0x01,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x07},
        {0x1F,0x31,0x1F},{0x1F,0x05,0x1B},{0x17,0x15,0x1D},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},
        {0x07,0x1C,0x07},{0x19,0x15,0x13},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x10,0x10,0x10},{0x00,0x00,0x00},
        {0x0C,0x12,0x1E},{0x1F,0x12,0x0C},{0x1E,0x12,0x12},{0x0C,0x12,0x1F},{0x0C,0x1A,0x14},{0x04,0x1F,0x05},{0x2E,0x2A,0x1E},{0x1F,0x02,0x1C},
        {0x00,0x1D,0x00},{0x20,0x1D,0x00},{0x1F,0x04,0x1A},{0x01,0x1F,0x00},{0x1E,0x04,0x1E},{0x1E,0x02,0x1E},{0x1E,0x12,0x1E},{0x3E,0x12,0x0C},
        {0x0C,0x12,0x3E},{0x1E,0x02,0x06},{0x14,0x12,0x0A},{0x02,0x0F,0x12},{0x1E,0x10,0x1E},{0x0E,0x10,0x0E},{0x1E,0x08,0x1E},{0x1A,0x04,0x1A},
        {0x2E,0x28,0x1E},{0x1A,0x12,0x16},
    };

    void text(int16_t x, int16_t y, const char *s, uint8_t c) {

        for (; *s; s++, x += 4) {
            const char ch = *s;
            if (ch < '!' || ch > 'z') continue;
            for (uint8_t i = 0; i < 3; i++) {
                for (uint8_t r = 0; r < 6; r++) {
                    if (Font[ch - '!'][i] >> r & 1) pixel(x + i, y + r, c);
                }
            }
        }

    }

    void boot() {

        chgame.boot();                                  // buttons; START held 3 s goes back to the menu
        gfx_begin(GFX_DIV2, GFX_12BPP);
        stagePalette();
        fillRows(0, GFX_H, Palettes::Colour::Black);
        gfx_flush();
        chgame.setFrameRate(FrameRate);

    }

    bool nextFrame() {

        if (!chgame.nextFrame()) return false;

        gfx_wait();                                     // the last frame is out: the framebuffer and card are free
        if (FXData::status() != FXData::Status::OK) FX::begin();
        FXData::newFrame();
        audio::update();
        return true;

    }

    void display() {

        stagePalette();
        inverted = false;
        gfx_flushAsync();

    }

    void setLayout(Layout layout, uint8_t yOffset) {

        current = layout;

        switch (layout) {

            case Layout::Game:
                clearColour = Palettes::Colour::Night;
                fillRows(0, ViewHeight, clearColour);
                fillRows(ViewHeight, GFX_H, Palettes::Colour::Black);
                hline(0, ViewHeight, GFX_W, Palettes::Colour::DeepStone);
                setOrigin(RoomX, RoomY - ScreenTopOffset + yOffset);
                setClip(0, 0, GFX_W, ViewHeight);
                break;

            case Layout::Letterbox:
                clearColour = Palettes::Colour::Black;
                fillRows(0, GFX_H, clearColour);
                setOrigin(0, LetterboxY);
                setClip(0, LetterboxY, GFX_W, LetterboxY + 64);
                break;

            case Layout::TitleMenu:
                clearColour = Palettes::Colour::Black;
                fillRows(0, GFX_H, clearColour);
                setOrigin(0, TitleMenuY);
                setClip(0, 0, GFX_W, GFX_H);
                break;

            case Layout::TextScroll:
                clearColour = Palettes::Colour::Black;
                fillRows(0, GFX_H, clearColour);
                setOrigin(0, TextScrollY0);
                setClip(0, TextScrollY0, GFX_W, TextScrollY1);
                break;

            default:
                clearColour = Palettes::Colour::Black;
                fillRows(0, GFX_H, clearColour);
                setOrigin(0, 0);
                setClip(0, 0, GFX_W, GFX_H);
                break;

        }

        layoutX = originX;
        layoutY = originY;
        layoutClip[0] = clipX0; layoutClip[1] = clipY0; layoutClip[2] = clipX1; layoutClip[3] = clipY1;

    }

    void setLayoutOrigin() {

        setOrigin(layoutX, layoutY);
        setClip(layoutClip[0], layoutClip[1], layoutClip[2], layoutClip[3]);

    }

    Layout layout() {

        return current;

    }

    void setOrigin(int16_t x, int16_t y) {

        originX = x;
        originY = y;

    }

    void setClip(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {

        clipX0 = x0 < 0 ? 0 : x0;
        clipY0 = y0 < 0 ? 0 : y0;
        clipX1 = x1 > GFX_W ? GFX_W : x1;
        clipY1 = y1 > GFX_H ? GFX_H : y1;

    }

    void useSplashPalette(bool on) {

        splashColours = on;

    }

    void invert(bool on) {

        inverted = on;

    }

    void fade(uint8_t width) {

        if (width == 0) return;

        const uint8_t c = clearColour;

        for (int16_t y = clipY0; y < clipY1; y++) {

            // The Arduboy's rows: even ones kept on the left, odd ones on the right.
            const bool odd = (y - originY) & 1;
            const int16_t x0 = odd ? clipX0 : clipX1 - width;
            const int16_t x1 = odd ? clipX0 + width : clipX1;

            hline(x0 < clipX0 ? clipX0 : x0, y, (x1 > clipX1 ? clipX1 : x1) - (x0 < clipX0 ? clipX0 : x0), c);

        }

    }

    void message(const char *line1, const char *line2, const char *line3, const char *line4) {

        gfx_wait();
        fillRows(0, GFX_H, Palettes::Colour::Black);
        text(4, 40, line1, Palettes::Colour::Yellow);
        text(4, 56, line2, Palettes::Colour::White);
        text(4, 64, line3, Palettes::Colour::White);
        text(4, 80, line4, Palettes::Colour::Stone);
        useSplashPalette(false);
        stagePalette();
        gfx_flush();

    }

}
