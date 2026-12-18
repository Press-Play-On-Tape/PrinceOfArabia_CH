#pragma once

// -----------------------------------------------------------------------------
//  Prince of Arabia on CHGame
//
//  The game was written for the Arduboy FX: a 128 x 64 black and white
//  screen, its levels, movement tables, cut scenes, tunes and pictures on the
//  FX flash chip. Arduboy2.h, ArduboyFX.h and ArduboyTonesFX.h in this folder
//  rebuild the parts of those libraries it uses on CHGame's (CHGame, CHGfx,
//  CHSd), so the game's code is nearly untouched:
//
//    the FX chip    ->  sdcard/POA.DAT on the SD card (scripts/make_data.py),
//                       read through RAM caches (FXData.cpp);
//    the pictures   ->  16-colour versions (art/), drawn into CHGfx's
//                       framebuffer at an origin and inside a clip;
//    the tunes      ->  CHGame melodies;
//    FX saves       ->  pages of the CH32X035's own flash (Save.cpp).
//
//  The screen (128 x 128) has three layouts:
//
//    Game:       the whole room, three rows of tiles 1:1, with a slice of the
//                rooms around it; the HUD along the bottom. The Arduboy
//                showed two of the three rows and scrolled between them
//                (Level's yOffset): here the origin takes the scroll back
//                out, so the room stays put.
//    Letterbox:  the cut scenes: the Arduboy's 128 x 64, centred.
//    TitleMenu:  the title: the logo at the top, the whole palace and its
//                menu below it (the Arduboy slid them past each other).
//    TextScroll: the scrolling story text and the credits: rows 12-116,
//                the frames' (0, 0) at row 12.
//    Full:       the splash.
// -----------------------------------------------------------------------------

#include <Arduino.h>
#include <CHGame.h>
#include "Palette.h"

using uint24_t = uint32_t;              // FX addresses (__uint24 on the AVR)

namespace CH {

    constexpr uint8_t  FrameRate     = 50;          // Constants::FrameRate (45 on the Arduboy)

    // The Game layout. A room is 10 tiles of 12 x 31: 120 x 93.
    constexpr int16_t  RoomX         = 4;           // the room's left edge on the screen
    constexpr int16_t  RoomY         = 11;          // its top (the room above shows 11 rows)
    constexpr int16_t  ViewHeight    = 116;         // the rows the level is drawn in
    constexpr int16_t  HudY          = 117;         // the HUD's rows, below a line at 116
    constexpr int16_t  ScreenTopOffset = 1;         // Constants::ScreenTopOffset: the Arduboy's room top

    // The Letterbox layout.
    constexpr int16_t  LetterboxY    = 32;

    // The TitleMenu layout: the menu frames put the palace at -24 and (on
    // CHGame) the logo at -64, so the palace's 88 rows end at the bottom.
    constexpr int16_t  TitleMenuY    = 64;

    // The TextScroll layout: 12 rows clear above and below.
    constexpr int16_t  TextScrollY0  = 12;
    constexpr int16_t  TextScrollY1  = 116;

    enum class Layout : uint8_t { Full, Letterbox, Game, TitleMenu, TextScroll };

    // Where drawing goes: the game's (0, 0) on the screen, and the clip
    // (screen pixels, x0 <= x < x1). Set by setLayout() and setOrigin().
    extern int16_t originX, originY;
    extern int16_t clipX0, clipY0, clipX1, clipY1;
    extern uint8_t clearColour;

    void boot();

    // One frame: true once a frame's time has come; then the last frame has
    // been sent (the framebuffer and the SD card are free) until display().
    bool nextFrame();
    void display();

    // Clears the screen and sets the origin, clip and background for a layout.
    // Game: yOffset is Level's (the Arduboy's scroll), taken back out.
    void setLayout(Layout layout, uint8_t yOffset = 0);
    Layout layout();
    void setOrigin(int16_t x, int16_t y);
    void setLayoutOrigin();                         // back to the layout's origin and clip (after a HUD or menu)
    void setClip(int16_t x0, int16_t y0, int16_t x1, int16_t y1);

    // The splash's colours, or the game's.
    void useSplashPalette(bool on);

    // The Arduboy's invert(): this frame in inverted colours.
    void invert(bool on);

    // FadeEffects' wipe, over the layout's clip: odd rows cleared in the
    // `width` columns on the left, even rows in those on the right.
    void fade(uint8_t width);

    // Drawing in the framebuffer, from flash (CHGfx's own run from RAM).
    void pixel(int16_t x, int16_t y, uint8_t c);
    void hline(int16_t x, int16_t y, int16_t w, uint8_t c);
    void text(int16_t x, int16_t y, const char *s, uint8_t c);         // 3 x 5 letters, 4 pixels apart

    // A message on a black screen (the SD card's problems).
    void message(const char *line1, const char *line2, const char *line3, const char *line4);

}
