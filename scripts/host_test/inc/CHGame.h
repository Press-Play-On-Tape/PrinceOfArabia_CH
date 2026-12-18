#pragma once
// Host stand-ins for the parts of CHGame and CHGfx Prince of Arabia uses
// (src/platform): enough to run it on a Mac and see its frames (run.sh).
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define A_BUTTON      (1u << 0)
#define B_BUTTON      (1u << 1)
#define UP_BUTTON     (1u << 2)
#define DOWN_BUTTON   (1u << 3)
#define LEFT_BUTTON   (1u << 4)
#define RIGHT_BUTTON  (1u << 5)
#define START_BUTTON  (1u << 6)
#define SELECT_BUTTON (1u << 7)

#define RAMFUNC(name)

struct HostChGame {
    uint32_t frameCount = 0;
    uint8_t now = 0;
    uint8_t fps = 60;
    void boot() {}
    bool nextFrame() { frameCount++; return true; }
    void pollButtons() {}
    uint8_t buttons() const { return now; }
    void setFrameRate(uint8_t f) { fps = f; }
};
extern HostChGame chgame;

#define GFX_W 128
#define GFX_H 128
#define GFX_FB_STRIDE (GFX_W / 2)
#define GFX_FB_BYTES (GFX_FB_STRIDE * GFX_H)
enum : uint8_t { GFX_16BPP = 0, GFX_12BPP = 1 };
enum : uint8_t { GFX_DIV2 = 2 };
extern uint8_t gfx_fb[GFX_FB_BYTES];
inline void gfx_begin(uint8_t, uint8_t) {}
void gfx_setPalette(const uint16_t *rgb565, uint8_t count);
void gfx_clear(uint8_t c);
void gfx_resetClip();
void gfx_pixel(int x, int y, uint8_t c);
void gfx_hline(int x, int y, int w, uint8_t c);
void gfx_text(int x, int y, const char *s, uint8_t c);
uint8_t *gfx_chunkScratch();
void gfx_flushAsync();
void gfx_wait();
inline void gfx_flush() { gfx_flushAsync(); gfx_wait(); }       // blocking
extern uint16_t gfx_panel[GFX_W * GFX_H];        // what the panel shows (RGB565): only flushes change it

namespace audio {
    struct Step { uint8_t hz, endHz, ms; };
    struct Effect { const Step *steps; uint8_t n, flags; };
    struct Melody { const uint8_t *notes; uint8_t count, unitMs, gapMs; };
    extern int melodies, stops;
    extern bool on, playing;
    inline void begin(const Effect *e, uint8_t n, bool o = true) { if (!e || !n) { fprintf(stderr, "no effects table\n"); abort(); } on = o; }
    inline void setOn(bool o) { on = o; }
    void melody(const Melody &m, bool loop = true);
    inline void stopMusic() { stops++; playing = false; }
    inline bool musicPlaying() { return playing; }
    inline void update() {}
}
#define AUDIO_STEP(hz, end, ms) { (uint8_t)(((hz) + 10) / 20), (uint8_t)(((end) + 10) / 20), (uint8_t)(((ms) + 1) / 2) }
#define AUDIO_REST(ms) { 0, 0, (uint8_t)(((ms) + 1) / 2) }
#define AUDIO_STEPS(name) static const audio::Step name[]
#define AUDIO_EFFECT(steps, flags) { steps, (uint8_t)(sizeof(steps) / sizeof((steps)[0])), (uint8_t)(flags) }

namespace save {
    constexpr uint32_t magic(const char (&s)[5]) { return (uint32_t)(uint8_t)s[0] | (uint32_t)(uint8_t)s[1] << 8 | (uint32_t)(uint8_t)s[2] << 16 | (uint32_t)(uint8_t)s[3] << 24; }
}
