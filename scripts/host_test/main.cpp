#include <cstdlib>
// Plays Prince of Arabia on this computer (not the board): an autopilot from
// the splash through the title and its cut scenes into the game, then a walk
// around each level (moving at random; every so often, the next level). It
// saves a frame of each new screen to shots/*.ppm (run.sh) and stops on any
// undefined behaviour (UBSan), a bad colour, drawing during a flush or an SD
// card error. It also saves and loads a game and checks the two match.
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <set>
#include "CHGame.h"

#include "sketch.cpp"                   // the .ino tabs, joined as scripts/build.sh does (run.sh)

extern long sdReads;
extern const char *hostCardRoot;
long hostDataReads = 0, hostPictureReads = 0;

static void shot(const std::string &name) {
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int i = 0; i < 128 * 128; i++) {
        uint16_t c = gfx_panel[i];
        uint8_t rgb[3] = { (uint8_t)((c >> 11) * 255 / 31), (uint8_t)((c >> 5 & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  %-34s sd blocks read so far %ld\n", chgame.frameCount, name.c_str(), sdReads);
}

// One frame with these buttons held; the panel shows it afterwards.
static void frame(uint8_t buttons) {
    chgame.now = buttons;
    loop();
}

static uint8_t press(uint32_t f, uint32_t every, uint8_t b) { return (f % every) == 0 ? b : 0; }

int main(int argc, char **argv) {

    const uint32_t frames = argc > 1 ? atoi(argv[1]) : 40000;
    setvbuf(stdout, nullptr, _IOLBF, 0);
    srand(1);

    // The card: no file is reported; the file in an SDCARD folder is found (run.sh makes both cards).
    hostCardRoot = "build/card_empty";
    if (FXData::begin() != FXData::Status::NoFile) { fprintf(stderr, "a card without POA.DAT was not reported\n"); return 1; }
    hostCardRoot = "build/card_folder";
    if (FXData::begin() != FXData::Status::OK) { fprintf(stderr, "POA.DAT in SDCARD/ was not found\n"); return 1; }
    hostCardRoot = "../../sdcard";
    printf("  card checks: a missing POA.DAT is reported, one in SDCARD/ is found\n");

    setup();

    std::set<std::string> seen;
    long gameData = 0, gamePics = 0;
    long gameFrames = 0, gameReads = 0, maxReads = 0, readHist[64] = {};
    uint8_t held = 0;
    uint32_t inLevel = 0, levelStart = 0;
    uint8_t lastLevel = 0;
    bool savedOnce = false;

    for (uint32_t f = 1; f <= frames; f++) {

        uint8_t buttons = 0;
        const uint8_t state = gamePlay.gameState;

        switch (state) {

            case GameState::SplashScreen_Init:
            case GameState::SplashScreen:
                if (f > 40) buttons = press(f, 8, A_BUTTON);
                break;

            case GameState::Title_Init:
            case GameState::Title:
                // The first time: RIGHT, A for the credits; A back after they've
                // scrolled; LEFT back to Start. Then on the main menu, A starts the game.
                {
                    static uint8_t creditsStep = 0; static uint32_t stepAt = 0;
                    const TitleScreenMode mode = cookie.getMode();
                    if (creditsStep < 4) {
                        if (f < stepAt) break;
                        if      (creditsStep == 0 && mode == TitleScreenMode::Main)    { buttons = RIGHT_BUTTON; creditsStep = 1; stepAt = f + 10; }
                        else if (creditsStep == 1 && mode == TitleScreenMode::Main)    { buttons = A_BUTTON;     creditsStep = 2; stepAt = f + 300; }
                        else if (creditsStep == 2 && mode == TitleScreenMode::Credits) { buttons = A_BUTTON;     creditsStep = 3; stepAt = f + 10; }
                        else if (creditsStep == 3 && mode == TitleScreenMode::Main)    { buttons = LEFT_BUTTON;  creditsStep = 4; stepAt = f + 10; }
                        break;
                    }
                    if (f < stepAt) break;
                    if (mode != TitleScreenMode::Intro) buttons = press(f, 70, A_BUTTON);
                    else buttons = (f % 500) == 0 ? A_BUTTON : 0;
                }
                break;

            default:
                // Wander: a new move every 40 frames (run, turn, jump, climb, crouch).
                if (f % 40 == 0) {
                    static const uint8_t moves[] = { RIGHT_BUTTON, LEFT_BUTTON, RIGHT_BUTTON | A_BUTTON, UP_BUTTON, DOWN_BUTTON,
                                                     LEFT_BUTTON | A_BUTTON, 0, RIGHT_BUTTON, A_BUTTON, UP_BUTTON | RIGHT_BUTTON };
                    held = moves[rand() % sizeof moves];
                }
                buttons = held;
                if (gamePlay.level == 1 && inLevel >= 300 && inLevel < 340 && !getenv("START_AT")) buttons = B_BUTTON;     // hold B: the menu
                if (state == GameState::Menu) buttons = (f % 60) == 0 ? B_BUTTON : 0;
                if (prince.isDead()) buttons = press(f, 30, A_BUTTON);
                // After a while, START: the level ends (POA_START_SKIPS_LEVEL).
                {
                    static const unsigned startAt = getenv("START_AT") ? atoi(getenv("START_AT")) : 1500;     // frames into a level
                    if (state == GameState::Game && inLevel >= startAt && (inLevel - startAt) % 30 == 0) buttons = START_BUTTON;
                }
                break;

        }

        const long readsBefore = sdReads, dataBefore = hostDataReads, picBefore = hostPictureReads;
        frame(buttons);
        if (gamePlay.gameState == GameState::Game) {
            const long n = sdReads - readsBefore;
            gameFrames++; gameReads += n; gameData += hostDataReads - dataBefore; gamePics += hostPictureReads - picBefore; if (n > maxReads) maxReads = n;
            if (n < 64) readHist[n]++; else readHist[63]++;
        }

        // A shot of each new screen: the state, the title's mode, the level and room.
        std::string name;
        switch (gamePlay.gameState) {
            case GameState::SplashScreen: name = "Splash"; break;
            case GameState::Title: name = "Title_" + std::to_string((int)cookie.getMode()); break;
            case GameState::Game: case GameState::Menu:
                name = "Level" + std::to_string(gamePlay.level) + "_" + std::to_string(level.getXLocation()) + "_" + std::to_string(level.getYLocation());
                if (gamePlay.gameState == GameState::Menu) name += "_Menu";
                break;
            default: break;
        }
        if (!name.empty() && !seen.count(name)) {
            // Wait a moment for the screen to settle (fades, cut scene frames).
            static std::string pending; static uint32_t at = 0;
            if (pending != name) { pending = name; at = f + 20; }
            else if (f >= at) { seen.insert(name); shot(name); }
        }

        // The scrolling screens part way through: 80 and 160 frames in.
        if (gamePlay.gameState == GameState::Title) {
            static int lastMode = -1; static uint32_t modeStart = 0;
            const int mode = (int)cookie.getMode();
            if (mode != lastMode) { lastMode = mode; modeStart = f; }
            const bool scrolls = mode == (int)TitleScreenMode::Credits || mode == (int)TitleScreenMode::IntroGame_1A ||
                                 mode == (int)TitleScreenMode::IntroGame_1B || mode == (int)TitleScreenMode::IntroGame_End;
            if (scrolls && (f - modeStart == 80 || f - modeStart == 160)) shot("Title_" + std::to_string(mode) + "_at" + std::to_string(f - modeStart));
            // SHOT_MODE=n (environment): every SHOT_EVERY'th frame of title mode n, for looking at an animation.
            static const char *shotMode = getenv("SHOT_MODE"), *shotEvery = getenv("SHOT_EVERY");
            if (shotMode && mode == atoi(shotMode) && (f - modeStart) % (shotEvery ? atoi(shotEvery) : 4) == 0 && f - modeStart < 400) {
                char n[64]; snprintf(n, sizeof n, "anim_%d_%03u", mode, f - modeStart); shot(n);
            }
        }

        // TRACE=a-b (environment): the prince and the room, every frame from a to b.
        {
            static const char *trace = getenv("TRACE");
            static unsigned a = 0, b = 0; static bool parsed = false;
            if (trace && !parsed) { sscanf(trace, "%u-%u", &a, &b); parsed = true; }
            if (trace && f >= a && f <= b && (gamePlay.gameState == GameState::Game || gamePlay.gameState == GameState::Game_StartLevel))
                printf("  trace %6u  level %u room %d,%d yOffset %d  prince x %d y %d stance %u dir %d  stack %s\n", f, gamePlay.level,
                       level.getXLocation(), level.getYLocation(), level.getYOffset(), prince.getX(), prince.getY(), (unsigned)prince.getStance(),
                       (int)prince.getDirection(), prince.isEmpty() ? "empty" : "busy");
        }

        // SHOT_RANGE=a-b (environment): every frame from a to b.
        {
            static const char *range = getenv("SHOT_RANGE");
            static unsigned a = 0, b = 0; static bool parsed = false;
            if (range && !parsed) { sscanf(range, "%u-%u", &a, &b); parsed = true; }
            if (range && f >= a && f <= b) { char n[64]; snprintf(n, sizeof n, "range_%06u_s%d_m%d", f, (int)gamePlay.gameState, (int)cookie.getMode()); shot(n); }
        }

        // The end: back on the title's menu after the last level.
        if (lastLevel >= MAX_LEVEL && gamePlay.gameState == GameState::Title && cookie.getMode() == TitleScreenMode::Main) {
            shot("Title_after_the_end");
            // The title's menu for each save state: a high score (H), a saved game (R).
            const bool score = cookie.hasSavedScore, saved = cookie.hasSavedLevel;
            for (int k = 0; k < 4; k++) {
                cookie.hasSavedScore = k & 1; cookie.hasSavedLevel = k & 2;
                title_Init();
                for (int i = 0; i < 3; i++) frame(0);
                shot(std::string("Title_menu_") + (k & 2 ? "R" : "") + (k & 1 ? "H" : ""));
            }
            cookie.hasSavedScore = score; cookie.hasSavedLevel = saved;
            break;
        }

        // The game: time in the level; after a while, the next one.
        if (gamePlay.gameState == GameState::Game) {
            if (gamePlay.level != lastLevel) { lastLevel = gamePlay.level; inLevel = 0; levelStart = f; }
            inLevel++;
            if (inLevel == 900) shot("Level" + std::to_string(gamePlay.level) + "_play");
            if (!savedOnce && inLevel == 600 && !getenv("START_AT")) {
                // Save, change, load: the cookie and the prince's stack come back.
                gfx_wait();                     // (inside a frame, as the game saves)
                Cookie before = cookie;
                saveCookie(false);
                uint8_t lvl = gamePlay.level;
                gamePlay.level = 99;
                loadCookie();
                if (gamePlay.level != lvl || memcmp(&before.level, &cookie.level, sizeof before.level) != 0) { fprintf(stderr, "save/load mismatch\n"); return 1; }
                printf("  frame %6u  saved and loaded the game (%u bytes)\n", f, (unsigned)sizeof(Cookie));
                savedOnce = true;
            }
            if (inLevel > 3000) { fprintf(stderr, "level %u: START didn't end it\n", gamePlay.level); return 1; }
        }

    }

    long acc = 0; int p95 = 0;
    for (int i = 0; i < 64; i++) { acc += readHist[i]; if (acc * 100 < gameFrames * 95) p95 = i + 1; }
    printf("game frames: %ld, SD blocks a frame: mean %.1f, 95%% at most %d, max %ld\n", gameFrames, gameFrames ? (double)gameReads / gameFrames : 0.0, p95, maxReads);
    printf("  of them: data cursor %.1f, streamed pictures %.1f\n", gameFrames ? (double)gameData / gameFrames : 0.0, gameFrames ? (double)gamePics / gameFrames : 0.0);
    printf("done: %u frames, %ld SD blocks, %d tunes started, %zu screens\n", chgame.frameCount, sdReads, audio::melodies, seen.size());
    return 0;

}
