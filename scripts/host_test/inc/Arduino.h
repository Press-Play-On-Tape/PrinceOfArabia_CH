#pragma once
// Host stand-in: Arduino.h, for the game and src/platform.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
uint32_t micros();
uint32_t millis();
#define PROGMEM
#define F(s) (s)
template <class T> T constrain(T v, T lo, T hi) { return v < lo ? lo : v > hi ? hi : v; }
inline long random(long lo, long hi) { return lo + rand() % (hi - lo); }
inline long random(long hi) { return rand() % hi; }
#define pgm_read_byte(p) (*(const uint8_t *)(p))
#define pgm_read_word(p) (*(const uint16_t *)(p))
#define pgm_read_dword(p) (*(const uint32_t *)(p))
