#pragma once

// -----------------------------------------------------------------------------
//  Arduboy2, as Prince of Arabia uses it, on CHGame (see CHPlatform.h).
//
//  The buttons have the Arduboy's names (CHGame's input header defines them,
//  with other bits, which the game only ever compares by name). The screen is
//  CHGfx's framebuffer (CH::setLayout()); WIDTH and HEIGHT stay the
//  Arduboy's, the size the game's own coordinates were written for.
// -----------------------------------------------------------------------------

#include "CHPlatform.h"
#include "ArduboyFX.h"
#include "Save.h"

#ifndef WIDTH
    #define WIDTH   128
    #define HEIGHT  64
#endif

#define ARDUBOY_NO_USB          // the CH32X035 has its own USB (boot only)

#define RED_LED     0
#define GREEN_LED   1
#define BLUE_LED    2

struct Point {
    int16_t x;
    int16_t y;
};

struct Rect {
    int16_t x;
    int16_t y;
    uint8_t width;
    uint8_t height;
};

// The sound setting, kept with the saved game (Save.h).
class Arduboy2Audio {

    public:

        static void begin();
        static void on();
        static void off();
        static void toggle();
        static bool enabled();
        static void saveOnOff();        // keep the setting (the Arduboy's EEPROM byte)

};

class Arduboy2Base {

    public:

        static Arduboy2Audio audio;

        static uint16_t frameCount;
        static uint8_t currentButtonState;
        static uint8_t previousButtonState;

        void boot()                                     { CH::boot(); }
        void setFrameRate(uint8_t rate)                 { chgame.setFrameRate(rate); }
        bool nextFrame();
        void pollButtons();
        void systemButtons()                            { }

        void invert(bool on)                            { CH::invert(on); }

        // The RGB LED: CHGame has none.
        void setRGBled(uint8_t, uint8_t, uint8_t)       { }
        void setRGBled(uint8_t, uint8_t)                { }
        void setRGBledRedOn()                           { }
        void setRGBledRedOff()                          { }
        void setRGBledGreenOn()                         { }
        void setRGBledGreenOff()                        { }
        void setRGBledBlueOn()                          { }
        void setRGBledBlueOff()                         { }

        static bool collide(Point point, Rect rect);
        static bool collide(Rect rect1, Rect rect2);

};
