#pragma once

// -----------------------------------------------------------------------------
//  ArduboyTonesFX, as Prince of Arabia uses it, on CHGame (see CHPlatform.h).
//
//  The tunes were (Hz, ms) pairs on the FX chip, played a note at a time.
//  scripts/make_data.py turns them into CHGame melodies (MIDI notes and
//  lengths) in sdcard/POA.DAT; tonesFromFX() loads one into RAM and CHGame's
//  sound plays it in the background.
// -----------------------------------------------------------------------------

#include "CHPlatform.h"

class ArduboyTonesFX {

    public:

        ArduboyTonesFX(bool (*)(), uint16_t *) { }

        void tonesFromFX(uint24_t tones);
        void noTone();
        bool playing();

        void fillBufferFromFX() { }     // CHGame's sound needs no topping up
        void volumeMode(uint8_t) { }

};
