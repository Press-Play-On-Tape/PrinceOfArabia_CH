#include "src/platform/Arduboy2.h"


// ----------------------------------------------------------------------------
//  The Press Play On Tape splash, as Regicide has it on CHGame: its pictures
//  (art/splash) and its own colours (Palettes::Splash), on the whole screen.
//  The game's colours come back when it is left.
//
void splashScreen_Init() {

    gamePlay.gameState = GameState::SplashScreen;
    CH::useSplashPalette(true);

}


// ----------------------------------------------------------------------------
//  Handle state updates .. 
//
void splashScreen() { 

    // A short wait first, so a held button does not skip straight over it ..

    if (titleScreenVars.counter < 16) {

        titleScreenVars.counter++;

    }
    else if (arduboy.pressedButtons() & (A_BUTTON | B_BUTTON)) {

        CH::useSplashPalette(false);
        CH::setLayout(CH::Layout::Letterbox);       // not the splash in the game's colours for a frame
        gamePlay.gameState = GameState::Title_Init;
        return;

    }


    //  Render the state ..

    constexpr int16_t CentreY = 32;

    FX::drawBitmap(32, CentreY + 17, CHImages::Splash_PPOT, 0, dbmNormal);

    uint8_t y = 17;

    switch (arduboy.getFrameCount() % 48) {

        case 12 ... 23:
            y = 30;
            [[fallthrough]];

        case 0 ... 11:
            FX::drawBitmap(91, CentreY + 25, CHImages::Splash_Arrow, 0, dbmNormal);
            break;

        case 24 ... 35:
            y = 31;
            break;

        default: // 36 ... 47:
            y = 32;
            break;

    }

    // At y = 17 the dot sits on the tape's border, so it is not drawn.

    if (y != 17) CH::pixel(52, CentreY + y, Palettes::Colour::White);     // white is 1 in both palettes

    if (y % 2 == 0) {
        FX::drawBitmap(45, CentreY + 28, CHImages::Splash_Spindle, 0, dbmNormal);
    }

}
