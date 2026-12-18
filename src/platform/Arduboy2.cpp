#include "Arduboy2.h"

Arduboy2Audio Arduboy2Base::audio;
uint16_t Arduboy2Base::frameCount = 0;
uint8_t Arduboy2Base::currentButtonState = 0;
uint8_t Arduboy2Base::previousButtonState = 0;

// One dummy effect: CHGame's sound stays off without an effects table. The
// game's sounds are all melodies (ArduboyTonesFX.cpp).
AUDIO_STEPS(NoSteps) = { AUDIO_REST(2) };
static const audio::Effect NoEffects[] = { AUDIO_EFFECT(NoSteps, 0) };

bool Arduboy2Base::nextFrame() {

    if (!CH::nextFrame()) return false;

    frameCount++;
    return true;

}

void Arduboy2Base::pollButtons() {

    chgame.pollButtons();
    previousButtonState = currentButtonState;
    currentButtonState = chgame.buttons();

}

bool Arduboy2Base::collide(Point point, Rect rect) {

    return (point.x >= rect.x) && (point.x < rect.x + rect.width) &&
           (point.y >= rect.y) && (point.y < rect.y + rect.height);

}

bool Arduboy2Base::collide(Rect rect1, Rect rect2) {

    return !(rect2.x >= rect1.x + rect1.width || rect2.x + rect2.width <= rect1.x ||
             rect2.y >= rect1.y + rect1.height || rect2.y + rect2.height <= rect1.y);

}


// -----------------------------------------------------------------------------

static bool soundOn = true;

void Arduboy2Audio::begin() {

    soundOn = CHSave::soundOn();
    audio::begin(NoEffects, 1, soundOn);

}

void Arduboy2Audio::on() {

    soundOn = true;
    audio::setOn(true);

}

void Arduboy2Audio::off() {

    soundOn = false;
    audio::setOn(false);

}

void Arduboy2Audio::toggle() {

    if (soundOn) off(); else on();

}

bool Arduboy2Audio::enabled() {

    return soundOn;

}

void Arduboy2Audio::saveOnOff() {

    CHSave::setSoundOn(soundOn);

}
