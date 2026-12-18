#include "ArduboyTonesFX.h"
#include "Tunes.h"

// The tunes are in flash (Tunes.h, the DAT's tune records): a tune's FX
// address picks its record (notes, ms a unit, repeats, 0, then MIDI note
// and length pairs, as scripts/make_data.py wrote it).
static audio::Melody melody;

void ArduboyTonesFX::tonesFromFX(uint24_t tones) {

    audio::stopMusic();

    if (tones < Tunes::First || tones >= Tunes::First + Tunes::Size) return;

    const uint8_t *tune = Tunes::Bytes + (tones - Tunes::First);
    if (tune[0] == 0 || tones - Tunes::First + 4 + 2 * tune[0] > Tunes::Size) return;

    melody.notes = tune + 4;
    melody.count = tune[0];
    melody.unitMs = tune[1];
    melody.gapMs = 0;
    audio::melody(melody, tune[2] != 0);

}

void ArduboyTonesFX::noTone() {

    audio::stopMusic();

}

bool ArduboyTonesFX::playing() {

    return audio::musicPlaying();

}
