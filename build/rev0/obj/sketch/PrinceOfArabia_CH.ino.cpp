#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/PrinceOfArabia_CH/PrinceOfArabia_CH.ino"
#include "src/utils/Arduboy2Ext.h"
#include "src/platform/ArduboyTonesFX.h"
#include "src/platform/ArduboyFX.h"  

#include "src/utils/Constants.h"
#include "src/utils/Enums.h"
#include "src/utils/Stack.h"
#include "src/utils/FadeEffects.h"
#include "src/entities/Entities.h"
#include "PrinceOfArabia_Prototypes.h"


#ifdef SAVE_MEMORY_USB
ARDUBOY_NO_USB
#endif

Arduboy2Ext arduboy;

#ifndef SAVE_MEMORY_SOUND
    
    uint16_t buffer[16]; 

    ArduboyTonesFX sound(arduboy.audio.enabled, buffer);
    
#endif


#ifdef DEBUG_LEVELS
uint8_t startLevel = STARTING_LEVEL;
#endif

Cookie cookie;
Stack <int16_t, Constants::StackSize> princeStack;
Prince &prince = cookie.prince;
Stack <int16_t, Constants::StackSize> enemyStack;
Mouse mouse;
uint8_t bCounter = 0;

#ifndef SAVE_MEMORY_ENEMY
Enemy &enemy = cookie.enemy;
#endif

Level &level = cookie.level;
GamePlay &gamePlay = cookie.gamePlay;
TitleScreenVars titleScreenVars;
MenuItem menu;

#ifndef SAVE_MEMORY_OTHER
    FadeEffects fadeEffect;
#endif

// The saved game holds the entities' stack pointers: point them at this
// build's stacks again after loading one.
void loadCookie() {

    FX::loadGameState((uint8_t*)&cookie, sizeof(cookie));
    prince.setStack(&princeStack);

    #ifndef SAVE_MEMORY_ENEMY
        enemy.setStack(&enemyStack);
    #endif

}

void setup() {

    arduboy.boot();
    FX::display(CLEAR_BUFFER);
    #ifndef SAVE_MEMORY_SYSTEM_BUTTONS
    arduboy.systemButtons();
    #endif

    #ifdef USE_LED
    #ifndef MICROCADE
    arduboy.setRGBled(0, 0, 0);
    #endif
    #endif

    #ifndef SAVE_MEMORY_SOUND
        arduboy.audio.begin();
    #endif

    arduboy.setFrameRate(Constants::FrameRate);

  #ifdef SAVE_TO_FX

    FX::begin(FX_DATA_PAGE, FX_SAVE_PAGE);
    loadCookie();

  #else

    FX::begin(FX_DATA_PAGE);
    EEPROM_Utils::loadCookie(cookie);

  #endif

    prince.setStack(&princeStack);

    #ifndef SAVE_MEMORY_ENEMY
        enemy.setStack(&enemyStack);
    #endif

    #ifdef SAVE_MEMORY_OTHER
        gamePlay.gameState = GameState::Game_Init;
    #else
        #ifdef SAVE_MEMORY_PPOT
            gamePlay.gameState = GameState::Title_Init;
        #else
            gamePlay.gameState = GameState::SplashScreen_Init;
        #endif
    #endif

}

void loop() {

    if (!arduboy.nextFrame()) return; 
    arduboy.pollButtons();

    // The screen's layout for the state (each frame starts clear, as the
    // Arduboy's did): the game's is set again by render(), once the room's
    // scroll for the frame is known.

    switch (gamePlay.gameState) {

        case GameState::SplashScreen_Init:
        case GameState::SplashScreen:
            CH::setLayout(CH::Layout::Full);
            break;

        case GameState::Title_Init:
        case GameState::Title:
            break;                              // title() sets it for the screen it draws

        default:
            CH::setLayout(CH::Layout::Game, level.getYOffset());
            break;

    }

    #ifndef SAVE_MEMORY_SOUND
        sound.fillBufferFromFX();
    #endif

    switch (gamePlay.gameState) {

        #ifndef SAVE_MEMORY_PPOT
            
            case GameState::SplashScreen_Init:

                splashScreen_Init();
                titleScreenVars.counter = 0;
                [[fallthrough]];

            case GameState::SplashScreen:

                splashScreen();
                break;
        #endif
        
        #ifndef SAVE_MEMORY_OTHER

            case GameState::Title_Init:

                #ifndef SAVE_MEMORY_SOUND
                    setSound(SoundIndex::Theme);
                #endif

                #ifndef SAVE_MEMORY_OTHER
                    fadeEffect.complete();
                #endif

                gamePlay.gameState = GameState::Title;
                
                title_Init();
                [[fallthrough]];

            case GameState::Title:

                title();
                break;

        #endif

        case GameState::Game_Init:

            #ifndef SAVE_MEMORY_SOUND
                sound.noTone();
            #endif
            
            game_Init();
            [[fallthrough]];

        case GameState::Game_StartLevel:
            game_StartLevel();
            game();
            break;

        case GameState::Game:
        #ifndef SAVE_MEMORY_OTHER
        case GameState::Menu:
        #endif

            game();
            break;


        default: break;

    }

    // Invert screen during play ?
    
    { 

        bool invert = false;
        
        switch (prince.getStance()) {

            case Stance::Pickup_Sword_3:
            case Stance::Pickup_Sword_5:
            case Stance::Drink_Tonic_Small_12:
            case Stance::Drink_Tonic_Small_14:
            case Stance::Drink_Tonic_Large_12:
            case Stance::Drink_Tonic_Large_14:
            case Stance::Drink_Tonic_Poison_12:
            case Stance::Drink_Tonic_Poison_14:
            case Stance::Drink_Tonic_Float_12:
            case Stance::Drink_Tonic_Float_14:
                invert = true;
                break;

        }    


        // Invert screen when striking player / enemy in sword fight ?
    
        Flash &flash = level.getFlash();
    
        #ifndef SAVE_MEMORY_ENEMY

            if (flash.frame == 1 && flash.type == FlashType::MirrorLevel12) {
                enemy.setStatus(Status::Dormant);
            }

        #endif

        if ((flash.frame == 2 || flash.frame == 4) && (flash.type == FlashType::SwordFight || flash.type == FlashType::MirrorLevel12)) {

            invert = true;

        }

        FX::enableOLED();
        arduboy.invert(invert);

    }


    // Handle fade effects ..

    #ifndef SAVE_MEMORY_OTHER
    
        if (!fadeEffect.isComplete()) {

            fadeEffect.draw(arduboy);
            fadeEffect.update();

        }

    #endif

    FX::display(CLEAR_BUFFER);

}

#line 1 "/Users/simonholmes/projects/PrinceOfArabia_CH/PrinceOfArabia_Game.ino"
#include "src/utils/Arduboy2Ext.h"  
#include "src/platform/ArduboyFX.h"  

#include "src/utils/Constants.h"
#include "src/utils/Enums.h"
#include "src/utils/Stack.h"
#include "src/entities/Entities.h"


void game_Init() {

    #ifdef DEBUG_LEVELS
        gamePlay.init(startLevel);      
    #else
        gamePlay.init(STARTING_LEVEL);      // Levels 1 - 13 normal game, 14 Standing Jumps, 15 Running Jumps
    #endif

    // CHGame: a game started past level 1 (STARTING_LEVEL, or DEBUG_LEVELS)
    // shows the cut scene after each level that it would have, begun at 1:
    // each level out through the gate moves to the next (Stance::Leave_Gate_14_End),
    // and the Invaders, after level 8, end on CutScene_7_PlayGame.

    if (cookie.getMode() == TitleScreenMode::IntroGame_1B) {

        uint8_t mode = static_cast<uint8_t>(TitleScreenMode::IntroGame_1B);

        for (uint8_t l = 1; l < gamePlay.level; l++) {

            mode = (mode == static_cast<uint8_t>(TitleScreenMode::MaxUniqueScenes)) ? static_cast<uint8_t>(TitleScreenMode::CutScene_2) : mode + 1;

            #ifndef SAVE_MEMORY_INVADER
                if (mode == static_cast<uint8_t>(TitleScreenMode::CutScene_7_Transition)) mode = static_cast<uint8_t>(TitleScreenMode::CutScene_7_PlayGame);
            #endif

        }

        cookie.setMode(static_cast<TitleScreenMode>(mode));

    }

}

void game_StartLevel() {

    #ifndef SAVE_MEMORY_OTHER
    fadeEffect.reset();
    #endif
    
    prince.setHealth(gamePlay.startOfLevelHealth < 3 ? 3 : gamePlay.startOfLevelHealth);
    prince.setHealthMax(gamePlay.startOfLevelHealthMax);
    gamePlay.restartLevel();

    #ifndef SAVE_MEMORY_ENEMY
        level.init_PositionChars(gamePlay, prince, enemy, false);
    #else
        level.init_PositionChars(gamePlay, prince, false);
    #endif

    gamePlay.gameState = GameState::Game;
    menu.init();
    mouse.init();
    level.clearSign();

    playGrab();

}

uint16_t getMenuData(uint24_t table) {

    uint8_t frameIndex = 0;

    if (prince.isDead()) frameIndex = frameIndex + 1;
    if (cookie.hasSavedLevel) frameIndex = frameIndex + 2;

    FX::seekDataArray(table, frameIndex, (uint8_t)menu.cursor * 2, 20);
    return FX::readPendingLastUInt16();
}

void game() {

    uint8_t justPressed = arduboy.justPressedButtons();
    uint8_t pressed = arduboy.pressedButtons();
    bool enemyIsVisible = false;

    #ifdef POA_START_SKIPS_LEVEL

        // CHGame, for testing: START ends the level. Levels 1-12 as walking out
        // through the gate does (Stance::Leave_Gate_14_End: the next cut scene,
        // then the next level, keeping the prince's health); the last level as
        // reaching the princess does, but without a high score.

        if ((justPressed & START_BUTTON) && gamePlay.gameState == GameState::Game && !prince.isDead()) {

            if (gamePlay.level == MAX_LEVEL) {

                gamePlay.gameState = GameState::Title;
                cookie.setMode(TitleScreenMode::CutScene_End);

                #ifndef SAVE_MEMORY_SOUND
                    setSound(SoundIndex::Victory);
                #endif

                return;

            }

            prince.clear();
            prince.push(Stance::Leave_Gate_14_End);

        }

    #endif
    bool sameLevelAsPrince = false;

    #if defined(POA_DEBUG) && defined(DEBUG_PRINCE_DETAILS)
    DEBUG_PRINT(F("Stance: "));
    DEBUG_PRINT(prince.getStance());
    DEBUG_PRINT(F(", Direction: "));
    DEBUG_PRINT((uint8_t)prince.getDirection());
    DEBUG_PRINT(F(", X: "));
    DEBUG_PRINT(prince.getX());
    DEBUG_PRINT(F(", Y: "));
    DEBUG_PRINT(prince.getY());
    DEBUG_PRINT(F(", yOffset: "));
    DEBUG_PRINTLN(level.getYOffset());
    #endif


    // Have we scrolled to another screen ?  Ignore if we are attacking right on the edge of the screen ..

    bool justEnteredRoom = false;
    
    switch (prince.getStance()) {

        case Stance::Sword_Attack_1_Start ... Stance::Sword_Attack_8_End:
            break;

        default:
            justEnteredRoom = testScroll(gamePlay, prince, level);
            break;

    }



    // Handle debugging actions ..
     
    #ifdef ALT_B_BUTTON

        if (justPressed & B_BUTTON) { // echo out details
            DEBUG_PRINT(F("St"));
            DEBUG_PRINT(prince.getStance());
            DEBUG_PRINT(F(" px"));
            DEBUG_PRINT(prince.getX());
            DEBUG_PRINT(F(" x"));
            DEBUG_PRINT(level.coordToTileIndexX((level.getXLocation() * Constants::TileWidth) + prince.getX()));
            DEBUG_PRINT(F(" "));
            DEBUG_PRINT((level.getXLocation() * Constants::TileWidth) + prince.getX());
            DEBUG_PRINT(F(" y"));
            DEBUG_PRINT(level.coordToTileIndexY((level.getYLocation() * Constants::TileHeight) + prince.getY()));
            DEBUG_PRINT(F(" "));
            DEBUG_PRINT(prince.getY());
            DEBUG_PRINT(F(" D"));
            DEBUG_PRINTLN(level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX()));
        }

    #endif

    #ifdef GIVE_SWORD
    prince.setSword(true);
    #endif



    // Update the objects ..

    if (titleScreenVars.counter > 0) titleScreenVars.counter--;

    if (mouse.update()) {

        Item item = level.getItemByIndex(ItemType::FloorButton1, ItemType::None, 5);

        level.openGate(item.data.floorButton.gate1, 255, 255);

        item.data.floorButton.frame = 1;
        item.data.floorButton.timeToFall = Constants::FallingTileSteppedOn;

    }

    prince.update(level.getXLocation(), level.getYLocation());

    #ifndef SAVE_MEMORY_ENEMY
    enemy.update();
    #endif
    
    #ifdef SAVE_MEMORY_SOUND
    LevelUpdate levelUpdate = level.update(arduboy, prince, gamePlay);
    #else 
    LevelUpdate levelUpdate = level.update(arduboy, prince, gamePlay, sound);
    #endif   


    if (levelUpdate == LevelUpdate::FloorCollapsedOnPrince) {
        
        switch (prince.getStance()) {

            // If the prince is falling as well then we do not lose health ..
            case Stance::Falling_Down_P2_1_Start ... Stance::Falling_Down_P2_6_End:
            case Stance::Falling_Down_P1_1_Start ... Stance::Falling_Down_P1_6_End:
            case Stance::Falling_Down_P0_1_Start ... Stance::Falling_Down_P0_6_End:
            case Stance::Falling_Down_M1_1_Start ... Stance::Falling_Down_M1_6_End:
            case Stance::Falling_Down_M2_1_Start ... Stance::Falling_Down_M2_6_End:
            case Stance::Falling_StepWalkRun_P0_4_8_1_Start ... Stance::Falling_StepWalkRun_P0_4_8_6_End:
            case Stance::Falling_StepWalkRun_P1_5_9_1_Start ... Stance::Falling_StepWalkRun_P1_5_9_6_End:
            case Stance::Falling_StepWalkRun_P2_10_1_Start ... Stance::Falling_StepWalkRun_P2_10_6_End:
            case Stance::Falling_StepWalkRun_P3_7_11_1_Start ... Stance::Falling_StepWalkRun_P3_7_11_6_End:
            case Stance::Falling_StepWalkRun_P6_1_Start ... Stance::Falling_StepWalkRun_P6_6_End:
                break;

            default:

                initFlash(prince, level, FlashType::None);

                if (prince.decHealth(1) == 0) {
                    
                    #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                    DEBUG_PRINTLN(F("pushDead 1"));
                    #endif

                    pushDead(prince, level, gamePlay, true, DeathType::Falling);
                }

                #ifndef SAVE_MEMORY_SOUND
                setSound(SoundIndex::Thump);
                #endif 
                                
                break;

        
        }

    }


    // Decrease timer and goto end of game if time out ..

    bool gameOver = gamePlay.update(arduboy);

    if (gameOver) {

        gamePlay.gameState = GameState::Title;
        cookie.setMode(TitleScreenMode::TimeOut);

        setTitleFrame(TitleFrameIndex::TimeOut_PoP_Frame);

        #ifndef SAVE_MEMORY_OTHER
        fadeEffect.reset();
        #endif

        #ifndef SAVE_MEMORY_SOUND
        setSound(SoundIndex::OutOfTime);
        #endif

    }

    if (menu.update()) {
        
        #ifdef USE_LED
        #ifndef MICROCADE
        arduboy.setRGBled(0, 0, 0);
        #else
        arduboy.setRGBledRedOn();
        arduboy.setRGBledBlueOn();
        #endif
        #endif

        gamePlay.gameState = GameState::Game;
    
    }

    // Is the prince within distance of the enemy (cycle through all enemies to find if any closest)?

    #ifndef SAVE_MEMORY_ENEMY

        //When sameLevelAsPrince is true, enemyIsVisible is always true, so enemyIsVisible can be left out in any logic where sameLevelAsPrince  is used
        isEnemyVisible(prince, enemy.isEmpty(), enemyIsVisible, sameLevelAsPrince, justEnteredRoom);


        // If within distance, we can draw swords if we have one!

        if (justPressed & B_BUTTON && sameLevelAsPrince && prince.getSword() && prince.getStance() == Stance::Upright && prince.isEmpty() && enemy.getHealth() > 0 && enemy.getEnemyType() != EnemyType::MirrorAfterChallengeL12 && enemy.getStatus() != Status::Dormant) {
            
            if (gamePlay.level != 4 || level.getXLocation() < 100) {

                prince.pushSequence(Stance::Draw_Sword_1_Start, Stance::Draw_Sword_6_End, Stance::Sword_Normal);
                justPressed = 0;

            }

        }


        // ---------------------------------------------------------------------------------------------------------------------------------------
        //  
        //  If enemy queue is empty then determine next move ..
        //
        // ---------------------------------------------------------------------------------------------------------------------------------------

        if (enemy.isEmpty() && !sameLevelAsPrince) {

            switch (enemy.getStance()) {

                case Stance::Sword_Normal:
                case Stance::Sword_Step_3_End:
                case Stance::Sword_Step_Back_3_End:
                    enemy.pushSequence(Stance::Pickup_Sword_7_PutAway, Stance::Pickup_Sword_16_End, Stance::Upright);
                    break;

            }


        }
        
        if (gamePlay.gameState == GameState::Game && enemy.isEmpty() && enemy.getStatus() == Status::Active && enemy.getDirection() != Direction::None && enemy.getEnemyType() != EnemyType::Mirror && enemy.getEnemyType() != EnemyType::MirrorAfterChallengeL12) {

            BaseEntity enemyBase = enemy.getActiveBase();

            int16_t xDelta = prince.getPosition().x - enemy.getPosition().x;
            int16_t yDelta = prince.getPosition().y - enemy.getPosition().y;

            switch (enemy.getStance()) {

                case Stance::Upright:

                    // Draw sword? Not if the prince is dead!

                    if (abs(xDelta) < 70 && yDelta == 0 && sameLevelAsPrince && !prince.isDead()) {

                        enemy.pushSequence(Stance::Draw_Sword_1_Start, Stance::Draw_Sword_6_End, Stance::Sword_Normal);

                    }

                    break;


                // The enemy is at the end of the move sequence, what next?

                case Stance::Sword_Step_3_End:
                case Stance::Sword_Step_Back_3_End:

                    if (yDelta == 0) {

                        switch(abs(xDelta)) {

                            // If the enemy and prince are within striking distance then stop the enemy moving forward ..

                            case 0 ... Constants::StrikeDistance:
                                enemy.push(Stance::Sword_Normal);
                                break;


                            // If the enemy and prince are close to striking distance then the enemy should either get ready for combat or move forward ..

                            case Constants::StrikeDistance + 1 ... 30:

                                if (prince.isSwordDrawn()) {

                                    enemy.push(Stance::Sword_Normal);

                                }
                                else {

                                    if (level.canMoveForward(enemyBase, Action::SwordStep, enemyBase.getDirection(), 0)) {
                                        enemy.pushSequence(Stance::Sword_Step_1_Start, Stance::Sword_Step_3_End);
                                    }
                                    else {
                                        enemy.push(Stance::Sword_Normal);  
                                    }
                                    
                                }

                                break;

                            default:

                                // If the enemy and prince are far apart then the enemy should advance on the prince ..

                                if (level.canMoveForward(enemyBase, Action::SwordStep, enemyBase.getDirection(), 0)) {
                                    enemy.pushSequence(Stance::Sword_Step_1_Start, Stance::Sword_Step_3_End);
                                }
                                else {
                                    enemy.push(Stance::Sword_Normal);  
                                } 

                                break;

                        }

                    }
                    
                    break;


                // The enemy is ready to attack / move / retreat ..

                case Stance::Sword_Normal:


                    // Has the enemy gone past the prince?  If so, turn around ..

                    if (xDelta > 0 && enemy.getDirection() == Direction::Left) {

                        enemy.setDirection(Direction::Right);
                        moveBackwardsWithSword(enemyBase, enemy);

                        if (prince.isSwordDrawn() && prince.getDirection() == Direction::Right) {

                            prince.setDirection(Direction::Left);
                            moveBackwardsWithSword(prince);

                        }
                        else if (!prince.isSwordDrawn() && xDelta <= 24) {
                    
                            #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                            DEBUG_PRINTLN(F("pushDead 2"));
                            #endif

                            pushDead(prince, level, gamePlay, true, DeathType::SwordFight);

                        }

                        break;

                    }

                    else if (xDelta < 0 && enemy.getDirection() == Direction::Right){

                        enemy.setDirection(Direction::Left);
                        moveBackwardsWithSword(enemyBase, enemy);

                        if (prince.isSwordDrawn() && prince.getDirection() == Direction::Left) {

                            prince.setDirection(Direction::Right);
                            moveBackwardsWithSword(prince);

                        }
                        else if (!prince.isSwordDrawn() && xDelta >= -24) {
                    
                            #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                            DEBUG_PRINTLN(F("pushDead 3"));
                            #endif

                            pushDead(prince, level, gamePlay, true, DeathType::SwordFight);
                            
                        }

                        break;

                    }


                    // Otherwise take action!

                    switch (prince.getStance()) {


                        // The prince is dying, put away the sword ..

                        case Stance::Falling_Dead_1_Start ... Stance::Falling_Dead_3_End:
                        case Stance::Falling_Dead_Blade_1_Start ... Stance::Falling_Dead_Blade_2_End:

                            enemy.pushSequence(Stance::Pickup_Sword_7_PutAway, Stance::Pickup_Sword_16_End, Stance::Upright);
                            break;


                        // The prince is attacking, can the enemy block the attack or move?

                        case Stance::Sword_Attack_1_Start ... Stance::Sword_Attack_2:

                            if (arduboy.randomLFSR(0, 12) == 0) {    

                                prince.clear();
                                prince.pushSequence(Stance::Attack_Block_1_Start, Stance::Attack_Block_3_End, Stance::Sword_Normal);
                                enemy.pushSequence(Stance::Attack_Block_1_Start, Stance::Attack_Block_3_End, Stance::Sword_Normal);
                                
                            }
                            else if (arduboy.randomLFSR(0, 12) == 0) {    

                                moveBackwardsWithSword(enemyBase, enemy);
                                
                            } 

                            break;


                        // The prince is attacking but its too late to move back, can the enemy block the attack?

                        case Stance::Sword_Attack_3 ... Stance::Sword_Attack_4:

                            if (arduboy.randomLFSR(0, 8) == 0) {    

                                prince.clear();
                                prince.pushSequence(Stance::Attack_Block_1_Start, Stance::Attack_Block_3_End, Stance::Sword_Normal);
                                enemy.pushSequence(Stance::Attack_Block_1_Start, Stance::Attack_Block_3_End, Stance::Sword_Normal);
                                
                            }

                            break;
                        
                        default:

                            if (yDelta == 0) {

                                switch(abs(xDelta)) {


                                    // If the enemy and prince are within striking distance then ..

                                    case 0 ... Constants::StrikeDistance:

                                        switch (prince.getStance()) {


                                            // The prince is dying, do nothing ..

                                            case Stance::Falling_Dead_1_Start ... Stance::Falling_Dead_3_End: 
                                            case Stance::Falling_Dead_Blade_1_Start ... Stance::Falling_Dead_Blade_2_End:
                                                break;


                                            // If the prince is ready for combat (but not attacking) then the enemy should attack ..

                                            case Stance::Attack_Block_1_Start ... Stance::Attack_Block_3_End:
                                            case Stance::Draw_Sword_1_Start ... Stance::Draw_Sword_6_End:
                                            case Stance::Sword_Step_1_Start ... Stance::Sword_Step_3_End:
                                            case Stance::Sword_Step_Back_1_Start ... Stance::Sword_Step_Back_3_End:
                                            case Stance::Sword_Normal:

                                                if ((enemy.getX() >= level.getXLocation() * Constants::TileWidth && enemy.getX() <= (level.getXLocation() + 12) * Constants::TileWidth) && 
                                                    (arduboy.randomLFSR(0, 16) == 0 || enemy.getDirection() == prince.getDirection())) {
                                                  
                                                    enemy.pushSequence(Stance::Sword_Attack_1_Start, Stance::Sword_Attack_8_End, Stance::Sword_Normal);

                                                }
                                                break;


                                            // The prince is not ready for combat, kill him immediately ..

                                            default:

                                                if (enemy.getX() >= level.getXLocation() * Constants::TileWidth && enemy.getX() <= (level.getXLocation() + 12) * Constants::TileWidth) {
                                                    enemy.pushSequence(Stance::Sword_Attack_1_Start, Stance::Sword_Attack_8_End, Stance::Sword_Normal);
                                                }
                                                break;

                                        }

                                        break;


                                    // If the enemy and prince are close to striking distance then the enemy should either get ready for combat or move forward ..

                                    case Constants::StrikeDistance + 1 ... Constants::StrikeDistance + 28:

                                        if (arduboy.randomLFSR(0, 16) == 0) {

                                            if (level.canMoveForward(enemyBase, Action::SwordStep, enemyBase.getDirection(), 0)) {
                                                enemy.pushSequence(Stance::Sword_Step_1_Start, Stance::Sword_Step_3_End); 
                                            }
                                            else {
                                                enemy.push(Stance::Sword_Normal);
                                            }

                                        }
                                        else {

                                            if (enemy.getStance() == Stance::Sword_Step_3_End) {
                                                enemy.push(Stance::Sword_Normal);
                                            }

                                        }

                                        break;

                                    default:

                                        // Advance on prince ..

                                        if (level.canMoveForward(enemyBase, Action::SwordStep, enemyBase.getDirection(), 0)) {
                                            enemy.pushSequence(Stance::Sword_Step_1_Start, Stance::Sword_Step_3_End);
                                        }
                                        else {
                                            enemy.push(Stance::Sword_Normal);
                                        }

                                        break;

                                }


                            }

                            break;

                    }

                    break;

            }

        }

    #endif


    // ---------------------------------------------------------------------------------------------------------------------------------------
    //  
    //  If prince queue is empty then accept input from player ..
    //
    // ---------------------------------------------------------------------------------------------------------------------------------------

    if (titleScreenVars.counter == 0 && gamePlay.gameState == GameState::Game && prince.isEmpty()) {


        CanFallResult canFallResult = level.canFall(prince, true);


        // Check to see if we can leave the level, otherwise 

        if (!prince.isDead() && !leaveLevel(prince, level)) {

            uint8_t btnFacingDirection = (prince.getDirection() == Direction::Right ? RIGHT_BUTTON : LEFT_BUTTON);
            uint8_t btnOppositeDirection = (prince.getDirection() == Direction::Right ? LEFT_BUTTON : RIGHT_BUTTON);

            switch (prince.getStance()) {

                case Stance::Upright:

                    fixPosition();  // Fix the position if we are not in positions 2, 6 or 10.

                    if ((pressed & btnFacingDirection) && (pressed & B_BUTTON)) {

                        if (level.canMoveForward(prince, Action::SmallStep, prince.getDirection(), 0)) {

                            prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End, Stance::Upright);
                            break;

                        }
                        else {

                            pressed = 0;
                            
                        }

                    }
                    else if (pressed & btnFacingDirection) {

                        if (level.canMoveForward(prince, Action::Step, prince.getDirection(), 0)) {

                            prince.push(Stance::Single_Step_1_Start);
                            break;

                        }
                        else if (level.canMoveForward(prince, Action::SmallStep, prince.getDirection(), 0)) {

                            prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End, Stance::Upright);
                            break;

                        }

                    }
                    else if (pressed & btnOppositeDirection) {

                        prince.pushSequence(Stance::Standing_Turn_1_Start, Stance::Standing_Turn_5_End, Stance::Upright_Turn);
                        break;

                    }
                    else if (pressed & A_BUTTON) {

                        processStandingJump(prince, level);
                        break;

                    }

                    if (pressed & DOWN_BUTTON) {
                    
                        CanClimbDownResult canClimbDownResult = level.canClimbDown(prince);
                        
                        if (canClimbDownResult == CanClimbDownResult::None) {

                            gamePlay.crouchTimer++;

                            if (gamePlay.crouchTimer == 4) {
                                prince.pushSequence(Stance::Crouch_1_Start, Stance::Crouch_3_End);
                            }

                        } 
                        
                        else {

                            // Basic climbing sequence for all, incuding CanClimbDownResult::ClimbDown

                            prince.pushSequence(Stance::Step_Climbing_15_End, Stance::Step_Climbing_1_Start, Stance::Jump_Up_A_14_End);
                            
                            switch (canClimbDownResult) {

                                case CanClimbDownResult::TurnThenClimbDown:
                                    prince.pushSequence(Stance::Standing_Turn_1_Start, Stance::Standing_Turn_5_End, Stance::Upright_Turn);
                                    break;

                                case CanClimbDownResult::StepThenTurnThenClimbDown:
                                    prince.pushSequence(Stance::Standing_Turn_1_Start, Stance::Standing_Turn_5_End, Stance::Upright_Turn);
                                    prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End, Stance::Upright);
                                    break;

                                case CanClimbDownResult::StepThenClimbDown:
                                    prince.pushSequence(Stance::Small_Step_6_End, Stance::Small_Step_1_Start, Stance::Upright);
                                    break;

                                default: break;
                            }

                            prince.setHangingCounter(150);

                        }

                    }

                    else if (pressed & UP_BUTTON) {

                        CanJumpUpResult jumpResult = level.canJumpUp(prince);
                        int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x);
                        int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y) - 1;

                        switch (jumpResult) {

                            case CanJumpUpResult::Jump:
                                prince.pushSequence(Stance::Jump_Up_A_1_Start, Stance::Jump_Up_A_14_End);
                                break;

                            case CanJumpUpResult::JumpThenFall:
                                pushJumpUp_Drop(prince);
                                break;

                            case CanJumpUpResult::JumpThenFall_HideHands:
                                prince.pushSequence(Stance::Jump_Up_Drop_HideHands_1_Start, Stance::Jump_Up_Drop_HideHands_19_End, Stance::Upright);
                                break;

                            case CanJumpUpResult::JumpThenFall_CollapseFloor:
                                {
                                    tileXIdx = tileXIdx + prince.getDirectionOffset(1);
                                    uint8_t itemIdx = level.getItem(ItemType::AppearingFloor, ItemType::CollapsingFloor, tileXIdx, tileYIdx);

                                    if (itemIdx != Constants::NoItemFound) {

                                        Item &item = level.getItem(itemIdx);
                                        item.data.collapsingFloor.timeToFall = Constants::FallingTileAbove;

                                    }

                                    pushJumpUp_Drop(prince);

                                }
                                break;

                            case CanJumpUpResult::JumpThenFall_CollapseFloorAbove:
                                {
                                    uint8_t itemIdx = level.getItem(ItemType::AppearingFloor, ItemType::CollapsingFloor, tileXIdx, tileYIdx);

                                    if (itemIdx != Constants::NoItemFound) {

                                        Item &item = level.getItem(itemIdx);
                                        item.data.collapsingFloor.timeToFall = Constants::FallingTileAbove;

                                    }

                                    pushJumpUp_Drop(prince);

                                }
                                break;

                            case CanJumpUpResult::StepThenJumpThenFall_CollapseFloor:
                                {
                                    tileXIdx = tileXIdx + prince.getDirectionOffset(1);
                                    uint8_t itemIdx = level.getItem(ItemType::AppearingFloor, ItemType::CollapsingFloor, tileXIdx, tileYIdx);

                                    if (itemIdx != Constants::NoItemFound) {

                                        Item &item = level.getItem(itemIdx);
                                        item.data.collapsingFloor.timeToFall = Constants::FallingTileAbove;

                                    }

                                    pushJumpUp_Drop(prince);
                                    prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End, Stance::Upright);

                                }
                                break;

                            case CanJumpUpResult::StepThenJump:
                                prince.pushSequence(Stance::Jump_Up_A_1_Start, Stance::Jump_Up_A_14_End);
                                prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End);
                                break;

                            case CanJumpUpResult::TurnThenJump:
                                prince.pushSequence(Stance::Jump_Up_A_1_Start, Stance::Jump_Up_A_14_End);
                                prince.pushSequence(Stance::Standing_Turn_1_Start, Stance::Standing_Turn_5_End, Stance::Upright_Turn);
                                break;

                            case CanJumpUpResult::JumpDist10:
                                prince.pushSequence(Stance::Jump_Up_B_1_Start, Stance::Jump_Up_B_14_End);
                                break;

                            default: break;

                        }

                    }

                    break;

                case Stance::Jump_Up_A_14_End:     // Hanging on ledge  (dist 2)..
                case Stance::Jump_Up_B_14_End: 
                case Stance::Straight_Drop_HangOn_6_End:
              
                    if (pressed & DOWN_BUTTON) {


                        // If on level 7, remove time remaining label as it jumps around as you drop ..

                        if (gamePlay.level == 7 && level.getXLocation() == 10 && level.getYLocation() == 0) {

                            gamePlay.timeRemaining = 0;

                        }


                        CanClimbDownPart2Result climbDownResult = level.canClimbDown_Part2(prince, 0);

                        switch (climbDownResult) {

                            case CanClimbDownPart2Result::Level_1_Under:
                                prince.pushSequence(Stance::Jump_Up_Drop_B_1_Start, Stance::Jump_Up_Drop_B_5_End, Stance::Upright);
                                break;

                            case CanClimbDownPart2Result::Level_1:
                                prince.pushSequence(Stance::Jump_Up_Drop_A_1_Start, Stance::Jump_Up_Drop_A_5_End, Stance::Upright);
                                break;

                            case CanClimbDownPart2Result::Falling:

                                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                DEBUG_PRINTLN(F("Jump_Up_A_14_End, Jump_Up_B_14_End, setFalling(1)"));
                                #endif

                                prince.setFalling(1);
                                prince.pushSequence(Stance::Jump_Up_Drop_C_1_Start, Stance::Jump_Up_Drop_C_5_End);
                                break;

                            default:
                                break;

                        }

                    }
                    else if (pressed & UP_BUTTON && !(gamePlay.level == 7 && level.getXLocation() == 10 && level.getYLocation() == 0)) {

                        if (level.canJumpUp_Part2(prince)) {
                            prince.pushSequence(Stance::Step_Climbing_1_Start, Stance::Step_Climbing_15_End, Stance::Upright);
                        }
                        else {
                            prince.pushSequence(Stance::Step_Climbing_Block_1_Start, Stance::Step_Climbing_Block_9_End, Stance::Upright);                        
                        }

                    }


                    // Drop after a period of time hanging ..

                    else if(prince.getHangingCounter() == 0) {

                        CanClimbDownPart2Result climbDownResult = level.canClimbDown_Part2(prince, 0);

                        switch (climbDownResult) {

                            case CanClimbDownPart2Result::Level_1_Under:
                                prince.pushSequence(Stance::Jump_Up_Drop_B_1_Start, Stance::Jump_Up_Drop_B_5_End, Stance::Upright);
                                break;

                            case CanClimbDownPart2Result::Level_1:
                                prince.pushSequence(Stance::Jump_Up_Drop_A_1_Start, Stance::Jump_Up_Drop_A_5_End, Stance::Upright);
                                break;

                            case CanClimbDownPart2Result::Falling:
                                
                                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                DEBUG_PRINTLN(F("Drop after hanging, setFalling(1)"));
                                #endif

                                prince.setFalling(1);
                                prince.pushSequence(Stance::Jump_Up_Drop_C_1_Start, Stance::Jump_Up_Drop_C_5_End);
                                break;

                            default:
                                break;

                        }

                    }

                    break;

                case Stance::Single_Step_1_Start:

                    // If the user is still holding the left / right button then escalate the movement to a run ..

                    if (pressed & btnFacingDirection) {

                        if (level.canMoveForward(prince, Action::RunStart, prince.getDirection(), 0)) {
                            prince.pushSequence(Stance::Run_Start_2, Stance::Run_Start_6_End);
                        }
                        else {
                            prince.pushSequence(Stance::Single_Step_2, Stance::Single_Step_8_End, Stance::Upright);
                        }

                    }
                    else if (!(pressed & btnFacingDirection)) {
                        prince.pushSequence(Stance::Single_Step_2, Stance::Single_Step_8_End, Stance::Upright);
                    }

                    break;

                case Stance::Run_Repeat_4:

                    if (canFallResult != CanFallResult::CanFall) {        
                            
                        if ((pressed & btnFacingDirection) && (pressed & A_BUTTON)) {

                            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_CANRUNNINGJUMP)
                            DEBUG_PRINTLN(F("LEFT_BUTTON & A_BUTTON, Running Jump from Run_Repeat_4"));
                            #endif

                            processRunJump(prince, level, sameLevelAsPrince);

                        }
                        else if (pressed & btnFacingDirection) {

                            if (level.canMoveForward(prince, Action::RunRepeat, prince.getDirection(), 0)) {

                                #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                                DEBUG_PRINTLN(F("RIGHT_BUTTON, Run Repeat (1)"));
                                #endif

                                prince.pushSequence(Stance::Run_Repeat_5_Mid, Stance::Run_Repeat_8_End);
                            }
                            else {

                                #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                                DEBUG_PRINTLN(F("RIGHT_BUTTON, Run Stop (1)"));
                                #endif

                                prince.pushSequence(Stance::Stopping_1_Start, Stance::Stopping_5_End, Stance::Upright);
                            }

                        }
                        else if (pressed & btnOppositeDirection) {

                            #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                            DEBUG_PRINTLN(F("LEFT_BUTTON, Switch Directions"));
                            #endif

                            processRunningTurn();

                        }
                        else if (!(pressed & btnFacingDirection)) {

                            #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                            DEBUG_PRINTLN(F("RIGHT_BUTTON, Run Stop (2)"));
                            #endif

                            prince.pushSequence(Stance::Stopping_1_Start, Stance::Stopping_5_End, Stance::Upright);
                        }

                    }

                    break;

                case Stance::Run_Start_6_End:
                case Stance::Run_Repeat_8_End:
                case Stance::Run_Repeat_8_End_Turn:

                    if (canFallResult != CanFallResult::CanFall) {    
                                
                        if ((pressed & btnFacingDirection) && (pressed & A_BUTTON)) {

                            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_CANRUNNINGJUMP)
                            DEBUG_PRINTLN(F("RIGHT_BUTTON & A_BUTTON, Running Jump from Run_Start_6_End, Run_Repeat_8_End or Run_Repeat_8_End_Turn"));
                            #endif

                            processRunJump(prince, level, /* enemyIsVisible & */ sameLevelAsPrince);

                        }
                        else if (pressed & btnFacingDirection) {

                            if (level.canMoveForward(prince, Action::RunRepeat, prince.getDirection(), 0)) {

                                #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                                DEBUG_PRINTLN(F("RIGHT_BUTTON, Running Repeat"));
                                #endif
                                
                                prince.pushSequence(Stance::Run_Repeat_1_Start, Stance::Run_Repeat_4);
                            }
                            else {

                                #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                                DEBUG_PRINTLN(F("RIGHT_BUTTON, Running Stop"));
                                #endif

                                prince.pushSequence(Stance::Stopping_1_Start, Stance::Stopping_5_End, Stance::Upright);
                            }

                        }
                        else if (pressed & btnOppositeDirection) {

                            #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                            DEBUG_PRINTLN(F("LEFT_BUTTON, Running Turn"));
                            #endif

                            processRunningTurn();

                        }
                        else if (!(pressed & btnFacingDirection)) {

                            #if defined(POA_DEBUG) && defined(DEBUG_PRINT_ACTION)
                            DEBUG_PRINTLN(F("RIGHT_BUTTON, Running Stop"));
                            #endif

                            prince.pushSequence(Stance::Stopping_1_Start, Stance::Stopping_5_End, Stance::Upright);
                        }

                    }

                    break;

                case Stance::Crouch_3_End:
                case Stance::Crouch_HOP_7_End:

                    if (prince.getCrouchingCounter() == 0) {

                        if (!(pressed & DOWN_BUTTON)) {

                            prince.pushSequence(Stance::Crouch_Stand_3, Stance::Crouch_Stand_12_End, Stance::Upright);

                        }
                        else if ((prince.getDirection() == Direction::Left && (pressed & LEFT_BUTTON)) || (prince.getDirection() == Direction::Right && (pressed & RIGHT_BUTTON))) {

                            if (level.canMoveForward(prince, Action::CrouchHop, prince.getDirection(), 0)) {
                                prince.pushSequence(Stance::Crouch_HOP_1_Start, Stance::Crouch_HOP_7_End);
                            }

                        }
                        else if (pressed & A_BUTTON) {

                            uint8_t itemIdx = level.canReachItem(prince, ItemType::Potion_Small, ItemType::Potion_Float);

                            if (itemIdx != Constants::NoItemFound) {

                                Item &item = level.getItem(itemIdx);
                                
                                switch (item.itemType) {

                                    case ItemType::Potion_Small:
                                    case ItemType::Potion_Large:
                                    case ItemType::Potion_Float:
                                        #ifndef SAVE_MEMORY_SOUND
                                            setSound(SoundIndex::Tada);
                                        #endif
                                        break;

                                    default:
                                        #ifndef SAVE_MEMORY_SOUND
                                            setSound(SoundIndex::Dead);
                                        #endif
                                        break;
                                    
                                }

                                uint8_t idx = static_cast<uint8_t>(item.itemType) - static_cast<uint8_t>(ItemType::Potion_Small); 
                                prince.pushSequence(Stance::Drink_Tonic_Small_1_Start + (idx * 15), Stance::Drink_Tonic_Small_15_End + (idx * 15), Stance::Upright);
                                item.itemType = ItemType::None;

                                break;

                            }

                            itemIdx = level.canReachItem(prince, ItemType::Sword);

                            if (itemIdx != Constants::NoItemFound) {

                                #ifndef SAVE_MEMORY_SOUND
                                    setSound(SoundIndex::Tada);
                                #endif

                                Item &item = level.getItem(itemIdx);
                                item.itemType = ItemType::None;
                                prince.setSword(true);
                                prince.clear();
                                prince.pushSequence(Stance::Pickup_Sword_1_Start, Stance::Pickup_Sword_16_End, Stance::Upright);

                            }

                        }

                    }

                    break;


                case Stance::Sword_Normal:

                    #ifndef SAVE_MEMORY_ENEMY

                        if ((pressed & A_BUTTON) ) {

                            prince.pushSequence(Stance::Pickup_Sword_7_PutAway, Stance::Pickup_Sword_16_End, Stance::Upright);

                            if (gamePlay.level == 12 && enemy.getEnemyType() == EnemyType::MirrorAttackingL12) {

                                switch (enemy.getStance()) {

                                    case Stance::Attack_Block_1_Start ... Stance::Attack_Block_3_End:
                                    case Stance::Draw_Sword_1_Start ... Stance::Draw_Sword_6_End:
                                    case Stance::Sword_Step_1_Start ... Stance::Sword_Step_3_End:
                                    case Stance::Sword_Step_Back_1_Start ... Stance::Sword_Step_Back_3_End:
                                    case Stance::Sword_Normal:

                                        enemy.setEnemyType(EnemyType::MirrorAfterChallengeL12);
                                        enemy.clear();
                                        enemy.pushSequence(Stance::Pickup_Sword_7_PutAway, Stance::Pickup_Sword_16_End, Stance::Upright);
                                        break;

                                        
                                }

                            }

                        }

                        else if (pressed & B_BUTTON) {

                            prince.pushSequence(Stance::Sword_Attack_1_Start, Stance::Sword_Attack_8_End, Stance::Sword_Normal);

                        }

                        else if (pressed & UP_BUTTON) { // Block attack?

                            switch (enemy.getStance()) {

                                // Block attack from enemy only if not all the way through sequence ..

                                case Stance::Sword_Attack_2 ... Stance::Sword_Attack_4:

                                    enemy.clear();
                                    enemy.pushSequence(Stance::Attack_Block_1_Start, Stance::Attack_Block_3_End, Stance::Sword_Normal);
                                    break;

                                default: break;

                            }

                            prince.pushSequence(Stance::Attack_Block_1_Start, Stance::Attack_Block_3_End, Stance::Sword_Normal);

                        }

                        else if ((pressed & btnFacingDirection) || (pressed & btnOppositeDirection)) {
                            
                            if (((pressed & RIGHT_BUTTON) && (prince.getDirection() == Direction::Right)) ||
                                 ((pressed & LEFT_BUTTON) &&  (prince.getDirection() == Direction::Left))) {

                                if (level.canMoveForward(prince, Action::SmallStep, prince.getDirection(), 0)) {
                                    prince.pushSequence(Stance::Sword_Step_1_Start, Stance::Sword_Step_3_End, Stance::Sword_Normal);
                                    break;
                                }

                            }
                            else {

                                if (level.canMoveForward(prince, Action::SmallStep, prince.getOppositeDirection(), Constants::OppositeDirection_Offset)) {
                                    prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);
                                    break;
                                }
                                
                            }

                        }

                        else {
                                
                            if (pressed & btnOppositeDirection) {

                                prince.pushSequence(Stance::Sword_Step_1_Start, Stance::Sword_Step_3_End, Stance::Sword_Normal);

                            }
                                
                            if (pressed & btnFacingDirection) {

                                prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);

                            }

                        }

                    #endif

                    break;
                

                default: break;

            }

        }

    }



    // Post input cleanup!

    if (!(pressed & DOWN_BUTTON)) {

        gamePlay.crouchTimer = 0;

    }



    // Handle menu

    #ifndef SAVE_MEMORY_OTHER
        switch (gamePlay.gameState) {

            case GameState::Game:

                #ifndef ALT_B_BUTTON
                    #ifndef SAVE_MEMORY_ENEMY
                    if ((pressed & B_BUTTON) && prince.isEmpty() && (!sameLevelAsPrince || enemy.getHealth() == 0 || prince.getHealth() == 0)) {
                    #else
                    if ((pressed & B_BUTTON) && prince.isEmpty() && (!sameLevelAsPrince || prince.getHealth() == 0)) {
                    #endif

                        if (bCounter > 4) {

                            gamePlay.gameState = GameState::Menu;
                            menu.direction = Direction::Left;
                            menu.cursor = static_cast<uint8_t>(MenuOption::Resume);
                            bCounter = 0;

                        }
                        else {
                            bCounter++;
                        }
                    
                    }
                    else {

                        bCounter = 0;

                    }

                #endif

                break;

            case GameState::Menu:
            {
                uint16_t options = getMenuData(MenuControlDataTable);
                if (justPressed & UP_BUTTON) {

                    menu.cursor = (options >> 8);
                }

                if (justPressed & DOWN_BUTTON) {

                    menu.cursor =  (options & 0xFF);
                }
            }

                if (justPressed & (A_BUTTON | B_BUTTON)) {
    
                        switch (static_cast<MenuOption>(menu.cursor)) {

                            case MenuOption::Resume:
                                menu.direction = Direction::Right;  
                                break;

                            case MenuOption::Sound:
                                menu.cursor = (uint8_t)MenuOption::Sound_Off - arduboy.audio.enabled();
                                break;

                            case MenuOption::Save:

                                cookie.hasSavedLevel = true;
                                gamePlay.saves++;
                                saveCookie(true);
                                menu.direction = Direction::Right;  
                                break;

                            case MenuOption::Load:

                                #ifdef SAVE_TO_FX

                                    loadCookie();

                                #else

                                    EEPROM_Utils::loadCookie(cookie);

                                #endif

                                menu.direction = Direction::Right;
                                break;

                            case MenuOption::MainMenu:
                                gamePlay.gameState = GameState::Title_Init;  
                                break;

                            case MenuOption::Clear:

                                menu.cursor = (uint8_t)MenuOption::Clear_Yes;
                                break;

                            case MenuOption::Sound_On:

                                arduboy.audio.on();
                                saveSoundState();
                                menu.direction = Direction::Right;
                                break;

                            case MenuOption::Sound_Off:

                                arduboy.audio.off();
                                saveSoundState();
                                menu.direction = Direction::Right;
                                break;

                            case MenuOption::Clear_Yes:

                                cookie.hasSavedLevel = false;
                                saveCookie(true);
                                menu.direction = Direction::Right;
                                break;

                            case MenuOption::Clear_No:

                                menu.cursor = (uint8_t)MenuOption::Clear;
                                break;

                            default: break;

                        }

                    justPressed = 0;

                }

                break;

            default: break;


        }
    #endif


    // ---------------------------------------------------------------------------------------------------------------------------------------
    //  
    //  Prince Queue handling ..
    //
    // ---------------------------------------------------------------------------------------------------------------------------------------

    if (prince.getStackFrame() == 0) {

        if (!prince.isEmpty()) {

            Point offset;

            int16_t newStance = prince.pop();
            prince.setStance(abs(newStance));


            // Handle specific events .. such as turning at end of sequences, falling after a land, etc.

            switch (prince.getStance()) {

                case Stance::Crouch_Stand_1_Start:
                case Stance::Jump_Up_Drop_A_5_End:
                case Stance::Jump_Up_Drop_B_5_End:
                case Stance::Jump_Up_Drop_HideHands_19_End:
                    level.rippleCollapsingFloors();
                    break;

                case Stance::Leave_Gate_14_End:

                    gamePlay.gameState = GameState::Title;
                    
                    #ifndef SAVE_MEMORY_SOUND
                        setSound(SoundIndex::Theme);
                    #endif

                    if (cookie.getMode() == TitleScreenMode::MaxUniqueScenes) {
                        cookie.setMode(TitleScreenMode::CutScene_2);
                    }
                    else {  
                        cookie.setMode(static_cast<TitleScreenMode>(static_cast<uint8_t>(cookie.getMode()) + 1));
                    }

                    gamePlay.startOfLevelHealth = prince.getHealth();
                    gamePlay.startOfLevelHealthMax = prince.getHealthMax();


                    gamePlay.incLevel();
                    break;

                case Stance::Upright_Turn:

                    newStance = Stance::Upright;
                    prince.setStance(Stance::Upright);
                    prince.changeDirection();
                    break;

                case Stance::Run_Repeat_8_End_Turn:

                    prince.changeDirection();
                    break;

                case Stance::Jump_Up_Drop_A_4: // Ripple collapsible floors.
                case Stance::Jump_Up_Drop_B_4: 

                    level.rippleCollapsingFloors();
                    break;

                case Stance::Jump_Up_Drop_C_5_End: // Falling after climbing down ..
                    {

                        CanFallResult canFall = level.canFall(prince, true);

                        switch (canFall) {

                            case CanFallResult::CanFall:
                                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                DEBUG_PRINT(F("FallSomMore at Jump_Up_Drop_C_5_End, incFalling() from "));
                                DEBUG_PRINT(prince.getFalling());
                                #endif

                                prince.incFalling();

                                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                DEBUG_PRINT(F(" to"));
                                DEBUG_PRINTLN(prince.getFalling());
                                #endif

                                prince.pushSequence(Stance::Jump_Up_Drop_C_1_Start, Stance::Jump_Up_Drop_C_5_End);
                                break;

                            case CanFallResult::CannotFall:
                                {
                                    uint8_t itemIdx = activateSpikes(prince, level);

                                    if (itemIdx == Constants::NoItemFound) {

                                        switch (prince.getFalling()) {

                                            case 1:

                                                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                                DEBUG_PRINTLN(F("Land and enter crouch, falling = 1"));
                                                #endif

                                                prince.pushSequence(Stance::Crouch_Stand_1_Start, Stance::Crouch_Stand_12_End, Stance::Upright);
                                                break;

                                            case 2:

                                                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                                DEBUG_PRINTLN(F("Land and enter crouch, falling = 2"));
                                                #endif

                                                prince.pushSequence(Stance::Crouch_Stand_1_Start, Stance::Crouch_Stand_12_End, Stance::Upright);
                                                prince.pushSequence(Stance::Falling_Injured_1_Start, Stance::Falling_Injured_2_End);

                                                if (!prince.getPotionFloat()) {

                                                    #ifndef SAVE_MEMORY_SOUND
                                                        setSound(SoundIndex::Thump);
                                                    #endif 

                                                    initFlash(prince, level, FlashType::None);

                                                    if (prince.decHealth(1) == 0) {
                        
                                                        #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                                        DEBUG_PRINTLN(F("pushDead 4"));
                                                        #endif

                                                        pushDead(prince, level, gamePlay, true, DeathType::Falling);

                                                    }

                                                }

                                                prince.setPotionFloat(false);

                                                break;

                                            default:    // Dead!

                                                if (!prince.getPotionFloat()) {
                        
                                                    #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                                    DEBUG_PRINTLN(F("pushDead 5"));
                                                    #endif

                                                    pushDead(prince, level, gamePlay, true, DeathType::Falling);

                                                }
                                                else {

                                                    prince.pushSequence(Stance::Crouch_Stand_1_Start, Stance::Crouch_Stand_12_End, Stance::Upright);
                                                    prince.pushSequence(Stance::Falling_Injured_1_Start, Stance::Falling_Injured_2_End);
                                                    prince.setPotionFloat(false);

                                                }

                                                break;

                                        }

                                    }
                                    else {
                                        
                                        #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                        DEBUG_PRINTLN(F("pushDead 6"));
                                        #endif

                                        pushDead(prince, level, gamePlay, true, DeathType::Spikes);

                                    }
                                }
                                break;

                            case CanFallResult::CanFallToHangingPosition:

                                prince.pushSequence(Stance::Straight_Drop_HangOn_1_Start, Stance::Straight_Drop_HangOn_6_End);
                                prince.setHangingCounter(90);
                                break;


                        }

                    }

                    break;

                case Stance::Falling_Down_P2_5_Check_CanFall:
                case Stance::Falling_Down_P1_5_Check_CanFall:
                case Stance::Falling_Down_P0_5_Check_CanFall:
                case Stance::Falling_Down_M1_5_Check_CanFall:
                case Stance::Falling_Down_M2_5_Check_CanFall:
                case Stance::Falling_StepWalkRun_P0_4_8_5_Check_CanFall:
                case Stance::Falling_StepWalkRun_P1_5_9_5_Check_CanFall:
                case Stance::Falling_StepWalkRun_P2_10_5_Check_CanFall:
                case Stance::Falling_StepWalkRun_P3_7_11_5_Check_CanFall:
                case Stance::Falling_StepWalkRun_P6_5_Check_CanFall:
                case Stance::Collide_Wall_P2_Start_End:
                case Stance::Collide_Wall_P1_Start_End:
                case Stance::Collide_Wall_P0_Start_End:
                case Stance::Collide_Wall_M1_Start_End:
                case Stance::Collide_Wall_M2_Start_End:
                    {

                        CanFallResult canFall = level.canFallSomeMore(prince);

                        if (canFall == CanFallResult::CanFall) { // Fall some more

                            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_CANJUMPUP)
                            DEBUG_PRINTLN(F("Fall some more"));
                            #endif

                            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                            DEBUG_PRINT(F("FallSomMore at *_Check_CanFall, incFalling() from "));
                            DEBUG_PRINT(prince.getFalling());
                            #endif

                            prince.incFalling();

                            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                            DEBUG_PRINT(F(" to "));
                            DEBUG_PRINTLN(prince.getFalling());
                            #endif

                            switch (prince.getStance()) {

                                case Stance::Collide_Wall_P2_Start_End:
                                case Stance::Collide_Wall_P1_Start_End:
                                case Stance::Collide_Wall_P0_Start_End:
                                case Stance::Collide_Wall_M1_Start_End:
                                case Stance::Collide_Wall_M2_Start_End: 
                                    prince.setPrevStance(Stance::None);
                                    break;

                                default:
                                    prince.setPrevStance(prince.getStance());
                                    break;

                            }

                            prince.pushSequence(Stance::Falling_Down_P0_1_Start, Stance::Falling_Down_P0_5_Check_CanFall);
                            prince.push(Stance::Falling_Down_P0_6_End);

                        }
                        else {

                            uint8_t itemIdx = activateSpikes(prince, level);

                            if (itemIdx == Constants::NoItemFound) {
                                    
                                switch (prince.getFalling()) {

                                    case 1:
                                        
                                        #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                        DEBUG_PRINTLN(F("Land and enter crouch, falling = 1"));
                                        #endif

                                        prince.pushSequence(Stance::Crouch_Stand_1_Start, Stance::Crouch_Stand_12_End, Stance::Upright);
                                        break;

                                    case 2:     // OK but lose some health as well
                                        
                                        #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                                        DEBUG_PRINTLN(F("Land and enter crouch, falling = 2"));
                                        #endif

                                        prince.pushSequence(Stance::Crouch_Stand_1_Start, Stance::Crouch_Stand_12_End, Stance::Upright);
                                        prince.pushSequence(Stance::Falling_Injured_1_Start, Stance::Falling_Injured_2_End);

                                        if (!prince.getPotionFloat()) {

                                            #ifndef SAVE_MEMORY_SOUND
                                                setSound(SoundIndex::Thump);
                                            #endif 

                                            initFlash(prince, level, FlashType::None);  

                                            if (prince.decHealth(1) == 0) {

                                                #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                                DEBUG_PRINTLN(F("pushDead 7"));
                                                #endif
    
                                                pushDead(prince, level, gamePlay, true, DeathType::Falling);

                                            }
                                        
                                        }

                                        prince.setPotionFloat(false);

                                        break;

                                    default:    // Dead!

                                        if (!prince.getPotionFloat()) {

                                            #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                            DEBUG_PRINTLN(F("pushDead 8"));
                                            #endif

                                            pushDead(prince, level, gamePlay, true, DeathType::Falling);

                                        }
                                        else {

                                            prince.pushSequence(Stance::Crouch_Stand_1_Start, Stance::Crouch_Stand_12_End, Stance::Upright);
                                            prince.pushSequence(Stance::Falling_Injured_1_Start, Stance::Falling_Injured_2_End);
                                            prince.setPotionFloat(false);

                                        }

                                        break;

                                }

                            }
                            else {

                                #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                DEBUG_PRINTLN(F("pushDead 9"));
                                #endif

                                pushDead(prince, level, gamePlay, true, DeathType::Spikes);

                            }

                            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_CANJUMPUP)
                            DEBUG_PRINT(F("End jump, stand up "));
                            DEBUG_PRINTLN(prince.getFalling());
                            #endif

                            switch (prince.getStance()) {

                                case Stance::Falling_StepWalkRun_P2_10_5_Check_CanFall:
                                case Stance::Falling_StepWalkRun_P0_4_8_5_Check_CanFall:
                                case Stance::Falling_StepWalkRun_P1_5_9_5_Check_CanFall:
                                case Stance::Falling_StepWalkRun_P3_7_11_5_Check_CanFall:
                                case Stance::Falling_StepWalkRun_P6_5_Check_CanFall:

                                    prince.push(prince.getStance() + 1);
                                    break;

                                case Stance::Falling_Down_P2_5_Check_CanFall:
                                case Stance::Falling_Down_P1_5_Check_CanFall:
                                case Stance::Falling_Down_P0_5_Check_CanFall:
                                case Stance::Falling_Down_M1_5_Check_CanFall:
                                case Stance::Falling_Down_M2_5_Check_CanFall:

                                    if (prince.getPrevStance() != Stance::None) {
                                        prince.push(prince.getPrevStance() + 1);
                                    }
                                    break;

                                default:  
                                    break;

                            }

                            prince.setPrevStance(Stance::None);

                        }

                    }

                    break;


                case Stance::Drink_Tonic_Small_14:
                    prince.incHealth(1);
                    break;


                case Stance::Drink_Tonic_Large_14:
                    prince.incHealthMax(1);
                    prince.setHealth(prince.getHealthMax());
                    break;


                case Stance::Drink_Tonic_Poison_14:
                    prince.incHealth(-1);

                    if (prince.getHealth() == 0) {

                        #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                        DEBUG_PRINTLN(F("pushDead 10"));
                        #endif

                        pushDead(prince, level, gamePlay, true, DeathType::Falling);

                    }
                    break;


                case Stance::Drink_Tonic_Float_14:
                    prince.setPotionFloat(true);
                    break;


                case Stance::Upright:

                    #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                    DEBUG_PRINTLN(F("Landed, setFalling(0)"));
                    #endif

                    prince.setFalling(0);
                    break;


                case Stance::Sword_Attack_5:
                    {
                        #ifndef SAVE_MEMORY_ENEMY
                            
                            int16_t xDelta = prince.getPosition().x - enemy.getPosition().x;
                            int16_t yDelta = prince.getPosition().y - enemy.getPosition().y;
                            int16_t enemyPos = enemy.getPosition().x - (level.getXLocation() * Constants::TileWidth);

                            if (enemyPos < 0 || enemyPos >= WIDTH) break;

                            if (abs(xDelta) <= Constants::StrikeDistance && yDelta == 0 && enemyIsVisible) {
                            
                                if (enemy.getEnemyType() == EnemyType::MirrorAttackingL12) {


                                    // Take the health from the prince!

                                    initFlash(prince, level, FlashType::SwordFight);

                                    #ifndef SAVE_MEMORY_SOUND
                                        setSound(SoundIndex::Strike);
                                    #endif 


                                    // Decrease the health of the prince and see if he has died ..

                                    if (prince.decHealth(1) == 0) {

                                        #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                        DEBUG_PRINTLN(F("pushDead 11"));
                                        #endif

                                        pushDead(prince, level, gamePlay, true, DeathType::SwordFight);
                                        
                                        enemy.clear();
                                        enemy.pushSequence(Stance::Pickup_Sword_7_PutAway, Stance::Pickup_Sword_16_End, Stance::Upright);
                                        enemy.pushSequence(Stance::Sword_Attack_6, Stance::Sword_Attack_8_End, Stance::Upright);

                                    }
                                    else {

                                        if (level.canMoveForward(enemy.getActiveBase(), Action::SmallStep, enemy.getOppositeDirection(), Constants::OppositeDirection_Offset)) {

                                            prince.clear();
                                            prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);
                                            break;

                                        }

                                    }

                                }
                                else {

                                    initFlash(enemy, level, FlashType::SwordFight);

                                    #ifndef SAVE_MEMORY_SOUND
                                        setSound(SoundIndex::Strike);
                                    #endif 

                                    if (enemy.decHealth(1) == 0) {

                                        
                                        // If we just killed Jaffar then open the exit gate ..

                                        if (gamePlay.level == 12 && enemy.getEnemyType() == EnemyType::Guard && enemy.getStatus() == Status::Active) {

                                            Item &exitDoor = level.getItem(Constants::Item_ExitDoor);

                                            if (exitDoor.data.exitDoor.direction != Direction::Up) {

                                                exitDoor.data.exitDoor.direction = Direction::Up;

                                            }

                                        }


                                        pushDead(enemy, true);
                                        
                                        prince.clear();
                                        prince.pushSequence(Stance::Pickup_Sword_7_PutAway, Stance::Pickup_Sword_16_End, Stance::Upright);
                                        prince.pushSequence(Stance::Sword_Attack_6, Stance::Sword_Attack_8_End, Stance::Upright);

                                    }
                                    else {

                                        BaseEntity enemyBase = enemy.getActiveBase();
                                        moveBackwardsWithSword(enemyBase, enemy);

                                    }

                                }

                            }

                        #endif

                    }

                    break;

                case Stance::Single_Step_1_Start ...Stance::Single_Step_8_End:
                case Stance::Small_Step_1_Start ...Stance::Small_Step_6_End:
                case Stance::Run_Start_1_Start ...Stance::Run_Start_6_End:
                case Stance::Run_Repeat_1_Start ... Stance::Run_Repeat_8_End:
                case Stance::Standing_Jumps_Start ... Stance::Standing_Jumps_End:
                case Stance::Running_Jumps_Start ... Stance::Running_Jumps_End:
                case Stance::Crouch_HOP_1_Start ... Stance::Crouch_HOP_7_End:

                    if (gamePlay.level == 4 && prince.getDirection() == Direction::Left) {

                        #ifndef SAVE_MEMORY_ENEMY

                            int16_t x = prince.getPosition().x / Constants::TileWidth;
                            int16_t y = prince.getPosition().y / Constants::TileHeight;

                            if (x == 104 && y == 0) {

                                enemy.setActiveEnemy(0);
                                
                                if (enemy.getStatus() == Status::Dormant_ActionReady) {

                                    enemy.setStatus(Status::Active);
                                    enemy.pushSequence(Stance::Run_Repeat_1_Start, Stance::Run_Repeat_8_End, Stance::Hide_Mirror);
                                    enemy.pushSequence(Stance::Run_Repeat_1_Start, Stance::Run_Repeat_8_End);
                                    enemy.pushSequence(Stance::Run_Repeat_1_Start, Stance::Run_Repeat_8_End);
                                    enemy.pushSequence(Stance::Run_Start_1_Start, Stance::Run_Start_6_End);

                                    prince.setHealth(1);
                                    
                                    Item &exitDoor = level.getItem(Constants::Item_ExitDoor);
                                    
                                    if (exitDoor.data.exitDoor.direction != Direction::Up) {

                                        exitDoor.data.exitDoor.direction = Direction::Up;

                                    }

                                }

                            }

                        #endif

                    }

                    if (prince.getStance() == Stance::Run_Repeat_3 || prince.getStance() == Stance::Run_Repeat_7) {

                        #ifndef SAVE_MEMORY_SOUND
                            if (!sound.playing()) {
                                setSound(SoundIndex::Step);
                            }
                        #endif

                    }

                    break;

            }

            getStance_Offsets(prince.getDirection(), offset, prince.getStance());
            prince.incX(offset.x * (newStance < 0 ? -1 : 1));
            prince.incY(offset.y * (newStance < 0 ? -1 : 1));


            // Has the player stepped on anything ?

            if (prince.isFootDown()) {


                // Check for floor buttons and collapsing floors ..

                ImageDetails imageDetails;
                prince.getImageDetails(imageDetails);


                // Test with player's toe ..

                int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x + imageDetails.toe);
                int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y);
                uint8_t itemIdx = level.getItem(ItemType::InteractiveItemType_Start, ItemType::InteractiveItemType_End, tileXIdx, tileYIdx);


                // If no match, test with player's heel ..

                // if (itemIdx == Constants::NoItemFound) {

                //     tileXIdx = level.coordToTileIndexX(prince.getPosition().x + imageDetails.heel);
                //     itemIdx = level.getItem(ItemType::InteractiveItemType_Start, ItemType::InteractiveItemType_End, tileXIdx, tileYIdx);

                // }


                // Level 12: are we passing the Mirror?

                #ifndef SAVE_MEMORY_ENEMY 
                    
                    if (gamePlay.level == 12 && enemy.getEnemyType() == EnemyType::MirrorAfterChallengeL12 && enemy.getStatus() == Status::Active) {

                        Flash &flash = level.getFlash();

                        if (flash.frame == 0) {

                            int8_t enemyTileXIdx = level.coordToTileIndexX(enemy.getPosition().x);
                            int8_t enemyTileYIdx = level.coordToTileIndexY(enemy.getPosition().y);
                            
                            if (tileXIdx == enemyTileXIdx && tileYIdx == enemyTileYIdx) {

                                initFlash(enemy, level, FlashType::MirrorLevel12);

                                #ifndef SAVE_MEMORY_SOUND
                                    setSound(SoundIndex::Tada);
                                #endif

                            }

                        }

                    }

                #endif


                if (itemIdx != Constants::NoItemFound) {

                    Item &item = level.getItem(itemIdx);

                    switch (item.itemType) {
                        
                        case ItemType::CollapsingFloor:

                            if (item.data.location.x == tileXIdx && item.data.location.y == tileYIdx && item.data.collapsingFloor.timeToFall == 0) {

                                item.data.collapsingFloor.timeToFall = item.data.collapsingFloor.defaultTimeToFall;

                            }

                            break;
                        
                        case ItemType::AppearingFloor:

                            item.data.appearingFloor.visible = true;
                            break;

                        case ItemType::FloorButton1:
                        case ItemType::FloorButton_NoEdgeTile:
                                                
                            level.openGate(item.data.floorButton.gate1, 255, 255);
                            level.openGate(item.data.floorButton.gate2, 255, 255);
                            level.openGate(item.data.floorButton.gate3, 255, 255);
                            item.data.floorButton.frame = 1;
                            item.data.floorButton.timeToFall = Constants::Button2FaillingTime;
                            

                            // Does the shadow step forward?
                            
                            if (gamePlay.level == 6 && item.data.floorButton.gate1 == 4) {

                                item.data.floorButton.gate1 = 0;

                                #ifndef SAVE_MEMORY_ENEMY
                                    enemy.pushSequence(Stance::Single_Step_1_Start, Stance::Single_Step_8_End, Stance::Upright);
                                    enemy.pushSequence(Stance::Delay_1_Start, Stance::Delay_8_End);
                                #endif
                                
                            }

                            break;

                        case ItemType::FloorButton2:
                        case ItemType::FloorButton4:

                            level.openGate(item.data.floorButton.gate1, (item.itemType == ItemType::FloorButton2 ? 10 : 20), 255);
                            level.openGate(item.data.floorButton.gate2, (item.itemType == ItemType::FloorButton2 ? 10 : 20), 255);
                            level.openGate(item.data.floorButton.gate3, (item.itemType == ItemType::FloorButton2 ? 10 : 20), 255);

                            item.data.floorButton.frame = 1;
                            item.data.floorButton.timeToFall = Constants::Button2FaillingTime;

                            break;

                        case ItemType::ExitDoor_Button:
                        case ItemType::ExitDoor_Button_Cropped:
                            {

                                Item &exitDoor = level.getItem(Constants::Item_ExitDoor);
                                
                                if (exitDoor.data.exitDoor.direction != Direction::Up) {

                                    item.data.exitDoor_Button.frame = 1;
                                    exitDoor.data.exitDoor.direction = Direction::Up;


                                    // Turn skeletons into fighters ..

                                    #ifndef SAVE_MEMORY_ENEMY
                                        
                                        for (uint8_t i = 0; i < Constants::Items_Count; i++) {

                                            Item &item = level.getItem(i);

                                            if (item.itemType == ItemType::Skeleton) {

                                                if (enemy.activateEnemy(item.data.location.x, item.data.location.y)) {

                                                    item.itemType = ItemType::None;

                                                }

                                            }

                                        }

                                    #endif

                                }

                            }

                            break;

                        case ItemType::Mirror_Button:
                            {
                                Item &mirror = level.getItemByIndex(ItemType::Mirror, ItemType::None, 1);

                                if (mirror.data.mirror.status != Status::Active) {

                                    mirror.data.mirror.status = Status::Active;
                                    #ifndef SAVE_MEMORY_ENEMY
                                        enemy.setActiveEnemy(0);
                                        enemy.setStatus(Status::Dormant_ActionReady);
                                    #endif

                                    Flash &flash = level.getFlash();
                                    flash.frame = 5;
                                    flash.type = FlashType::SwordFight;
                                    flash.x = mirror.data.location.x;
                                    flash.y = mirror.data.location.y;       

                                }                          

                            }

                            break;

                        case ItemType::Spikes:

                           if (prince.getHealth() > 0) {

                                activateSpikes(prince, level);

                                if (level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX()) > 2) {
                                        
                                    switch (prince.getStance()) {

                                        case Stance::Run_Start_2 ... Stance::Run_Start_6_End:  // Skip starting run ..
                                        case Stance::Run_Repeat_1_Start ... Stance::Run_Repeat_8_End:
                                        case Stance::Running_Jumps_Start ... Stance::Running_Jumps_End:
                                        // case Stance::Standing_Jumps_Start ... Stance::Standing_Jumps_End:
                                        case Stance::Standing_Jump_36_7 ... Stance::Standing_Jump_36_18_End:
                                        case Stance::Standing_Jump_32_7 ... Stance::Standing_Jump_32_16_End:
                                        case Stance::Standing_Jump_28_7 ... Stance::Standing_Jump_28_16_End:
                                        case Stance::Standing_Jump_24_7 ... Stance::Standing_Jump_24_16_End:
                                        case Stance::Standing_Jump_20_7 ... Stance::Standing_Jump_20_16_End:
                                        case Stance::Standing_Jump_DL_40_7 ... Stance::Standing_Jump_DL_40_16_End:
                                        case Stance::Standing_Jump_DL_36_7 ... Stance::Standing_Jump_DL_36_16_End:
                                        case Stance::Standing_Jump_GL_40_7 ... Stance::Standing_Jump_GL_40_18_End:
                                        case Stance::Standing_Jump_GL_36_7 ... Stance::Standing_Jump_GL_36_18_End:
                                        case Stance::Standing_Jump_GL_32_7 ... Stance::Standing_Jump_GL_32_18_End:
                                        case Stance::Standing_Jump_GL_28_7 ... Stance::Standing_Jump_GL_28_18_End:

                                            #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                            DEBUG_PRINTLN(F("pushDead 12"));
                                            #endif

                                            pushDead(prince, level, gamePlay, true, DeathType::Spikes);
                                            break;

                                        default:
                                            break;

                                    }

                                }

                           }

                            break;

                        default: break;

                    }

                }

            }



            #if defined(POA_DEBUG) && defined(DEBUG_PRINCE_DETAILS)
            DEBUG_PRINT(F("Stance: "));
            DEBUG_PRINT(prince.getStance());
            DEBUG_PRINT(F(", Direction: "));
            DEBUG_PRINT((uint8_t)prince.getDirection());
            DEBUG_PRINT(F(", xOffset: "));
            DEBUG_PRINT(offset.x);
            DEBUG_PRINT(F(", yOffset: "));
            DEBUG_PRINTLN(offset.y);
            #endif

        }
        else {


            // Nothing in the queue .. stand around doing nothing !

            prince.setIgnoreWallCollisions(false);

        }

    }

    if (gamePlay.gameState == GameState::Game) {

        // Blade?
        
        if (prince.getHealth() > 0) {

            handleBlades();

        }

    }


    // ---------------------------------------------------------------------------------------------------------------------------------------
    //  
    //  Enemy Queue handling ..
    //
    // ---------------------------------------------------------------------------------------------------------------------------------------

    #ifndef SAVE_MEMORY_ENEMY
        
        if (enemy.getStackFrame() == 0) {

            if (enemy.getStatus() == Status::Active && !enemy.isEmpty()) {

                Point offset;

                int16_t newStance = enemy.pop();
                enemy.setStance(abs(newStance));

                switch (enemy.getStance()) {

                    case Stance::Hide_Mirror:
                        enemy.setStatus(Status::Dormant_ActionDone);
                        break;

                    case Stance::Sword_Attack_5:
                        {

                            int16_t xDelta = prince.getPosition().x - enemy.getPosition().x;
                            int16_t yDelta = prince.getPosition().y - enemy.getPosition().y;
                            int16_t enemyPos = enemy.getPosition().x - (level.getXLocation() * Constants::TileWidth);

                            if (enemyPos < 0 || enemyPos >= WIDTH) break;

                            switch (prince.getStance()) {

                                case Stance::Sword_Normal:
                                case Stance::Draw_Sword_1_Start ... Stance::Draw_Sword_6_End:
                                case Stance::Sword_Attack_1_Start ... Stance::Sword_Attack_8_End:
                                case Stance::Sword_Step_1_Start ... Stance::Sword_Step_3_End:
                                case Stance::Sword_Step_Back_1_Start ... Stance::Sword_Step_Back_3_End:

                                    if(abs(xDelta) < Constants::StrikeDistance && yDelta == 0) {

                                        initFlash(prince, level, FlashType::SwordFight);

                                        #ifndef SAVE_MEMORY_SOUND
                                            setSound(SoundIndex::Strike);
                                        #endif 


                                        // If they are facing the same direction then the prince has been stabbed in the back .. immediate death.

                                        uint8_t healthToLose = 1;

                                        if (prince.getDirection() == enemy.getDirection()) {

                                            healthToLose = prince.getHealth();

                                        }

                                        if (prince.decHealth(healthToLose) == 0) {

                                            #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                            DEBUG_PRINTLN(F("pushDead 13"));
                                            #endif

                                            pushDead(prince, level, gamePlay, true, DeathType::SwordFight);

                                        }
                                        else {

                                            if (level.canMoveForward(enemy.getActiveBase(), Action::SmallStep, enemy.getOppositeDirection(), Constants::OppositeDirection_Offset)) {

                                                prince.clear();
                                                prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);
                                                break;

                                            }

                                        }

                                    }

                                    break;

                                case Stance::Falling_Dead_1_Start ... Stance::Falling_Dead_3_End: // Already dying ..
                                case Stance::Falling_Dead_Blade_1_Start ... Stance::Falling_Dead_Blade_2_End:

                                    break;

                                default:

                                    if(abs(xDelta) < Constants::StrikeDistance && yDelta == 0) {

                                        #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
                                        DEBUG_PRINTLN(F("pushDead 14"));
                                        #endif

                                        pushDead(prince, level, gamePlay, true, DeathType::SwordFight);

                                    }

                                    break;                            

                            }

                        }

                        break;

                    case Stance::Delay_8_End:
                        {
                            Item &gate = level.getItemByIndex(ItemType::Gate, ItemType::Gate_StayOpen, 4);

                            gate.data.gate.closingDelay = 10;
                            gate.data.gate.closingDelayMax = 255;
                            gate.data.gate.movement = GateMovement::GoingDown;
                            gate.itemType = ItemType::Gate_StayClosed;           
                        }
                        break;


                }


                // Move enemy .. 

                getStance_Offsets(enemy.getDirection(), offset, enemy.getStance());
                enemy.incX(offset.x * (newStance < 0 ? -1 : 1));
                enemy.incY(offset.y * (newStance < 0 ? -1 : 1));

            }

        }

    #endif


    // ---------------------------------------------------------------------------------------------------------------------------------------
    //  
    //  Falling ..
    //
    // ---------------------------------------------------------------------------------------------------------------------------------------

    {
        CanFallResult canFall = level.canFall(prince, false);

        #if defined(POA_DEBUG) && defined(DEBUG_ACTION_CANFALL)
        DEBUG_PRINT("Can Fall: Result ");
        DEBUG_PRINT((uint8_t)canFall);
        DEBUG_PRINT(", IgnoreCol ");
        DEBUG_PRINT(prince.getIgnoreWallCollisions());
        DEBUG_PRINT(", FootDown ");
        DEBUG_PRINT(prince.isFootDown());
        DEBUG_PRINT(", Falling ");
        DEBUG_PRINT(prince.getFalling());
        DEBUG_PRINTLN("");
        #endif

        if (!prince.getIgnoreWallCollisions() && prince.isFootDown() && canFall == CanFallResult::CanFall && prince.getFalling() == 0) {

            uint8_t distToEdgeOfCurrentTile = level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX());
                                                
            #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
            DEBUG_PRINTLN(F("Starting to fall, setFalling(1)"));
            #endif

            prince.clear();
            prince.setFalling(1);
            prince.setPrevStance(prince.getStance());


            // If we are at the edge of a tile and their is an adjacent wall, then we need to fall straight down otherwise fall in an arc ..

            bool fallStraight = false;
    
            if (distToEdgeOfCurrentTile <= 7) {

                int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x) + (prince.getDirection() == Direction::Left ? -1 : 1) - level.getXLocation();
                int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y) + 1 - level.getYLocation();
                int8_t fgTile = level.getTile(Layer::Foreground, tileXIdx, tileYIdx, TILE_FLOOR_BASIC);

                WallTileResults wallTileResult = level.isWallTile(fgTile, Constants::CoordNone, Constants::CoordNone);

                if (wallTileResult != WallTileResults::None) {

                    fallStraight = true;

                }

            }

            if (fallStraight) {

                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                DEBUG_PRINT(F("Falling straight down, distToEdge: "));
                DEBUG_PRINTLN(distToEdgeOfCurrentTile);
                #endif
                
                switch (distToEdgeOfCurrentTile) {

                    case 0:
                        prince.pushSequence(Stance::Falling_Down_M2_1_Start, Stance::Falling_Down_M2_5_Check_CanFall);
                        prince.setPrevStance(Stance::Falling_Down_M2_5_Check_CanFall);
                        break;

                    case 1:
                    case 5:
                    case 9:
                        prince.pushSequence(Stance::Falling_Down_M1_1_Start, Stance::Falling_Down_M1_5_Check_CanFall);
                        prince.setPrevStance(Stance::Falling_Down_M1_5_Check_CanFall);
                        break;

                    case 3:
                    case 7:
                        prince.pushSequence(Stance::Falling_Down_P1_1_Start, Stance::Falling_Down_P1_5_Check_CanFall);
                        prince.setPrevStance(Stance::Falling_Down_P1_5_Check_CanFall);
                        break;

                    case 4:
                    case 8:
                        prince.pushSequence(Stance::Falling_Down_P2_1_Start, Stance::Falling_Down_P2_5_Check_CanFall);
                        prince.setPrevStance(Stance::Falling_Down_P2_5_Check_CanFall);
                        break;

                    case 2:
                    case 6:
                    case 10:
                        prince.pushSequence(Stance::Falling_Down_P0_1_Start, Stance::Falling_Down_P0_5_Check_CanFall);
                        prince.setPrevStance(Stance::Falling_Down_P0_5_Check_CanFall);
                        break;

                }

            }
            else {

                #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
                DEBUG_PRINT(F("Falling in arc, x % 12 ="));
                DEBUG_PRINTLN(prince.getX() % 12);
                #endif

                switch (prince.getX() % 12) {

                    case 0:
                    case 4:
                    case 8:
                        prince.pushSequence(Stance::Falling_StepWalkRun_P0_4_8_1_Start, Stance::Falling_StepWalkRun_P0_4_8_5_Check_CanFall);  // Dist 6,31
                        prince.setPrevStance(Stance::Falling_StepWalkRun_P0_4_8_5_Check_CanFall);
                        break;

                    case 1:
                    case 5:
                    case 9:
                        prince.pushSequence(Stance::Falling_StepWalkRun_P1_5_9_1_Start, Stance::Falling_StepWalkRun_P1_5_9_5_Check_CanFall);  // Dist 7,31
                        prince.setPrevStance(Stance::Falling_StepWalkRun_P1_5_9_5_Check_CanFall);
                        break;

                    case 2:
                    case 10:
                        prince.pushSequence(Stance::Falling_StepWalkRun_P2_10_1_Start, Stance::Falling_StepWalkRun_P2_10_5_Check_CanFall);  // Dist 8,31
                        prince.setPrevStance(Stance::Falling_StepWalkRun_P2_10_5_Check_CanFall);
                        break;

                    case 6:
                        prince.pushSequence(Stance::Falling_StepWalkRun_P6_1_Start, Stance::Falling_StepWalkRun_P6_5_Check_CanFall);  // Dist 4,31
                        prince.setPrevStance(Stance::Falling_StepWalkRun_P6_5_Check_CanFall);
                        break;

                    default: // case 3, 7, 11
                        prince.pushSequence(Stance::Falling_StepWalkRun_P3_7_11_1_Start, Stance::Falling_StepWalkRun_P3_7_11_5_Check_CanFall);  // Dist 9,31
                        prince.setPrevStance(Stance::Falling_StepWalkRun_P3_7_11_5_Check_CanFall);
                        break;

                }

            }

        }

    }


    // If in the air and touching wall, then move backwards ..

    if (!prince.getIgnoreWallCollisions() && prince.inAir() && prince.getFalling() == 0 && level.collideWithWall(prince)) {

        #if defined(POA_DEBUG) && defined(DEBUG_ACTION_COLLIDEWITHWALL)
        DEBUG_PRINT(F("Collide with wall - X:"));
        DEBUG_PRINT(prince.getX());
        DEBUG_PRINT(F(", Y:"));
        DEBUG_PRINT(prince.getY());
        DEBUG_PRINT(F(", inAir:"));
        DEBUG_PRINT(prince.inAir());
        DEBUG_PRINT(F(", falling:"));
        DEBUG_PRINT(prince.getFalling());
        DEBUG_PRINT(F(", Coll:"));
        DEBUG_PRINTLN(level.collideWithWall(prince));
        #endif

        #if defined(POA_DEBUG) && defined(DEBUG_ACTION_FALLING)
        DEBUG_PRINTLN(F("Collide with wall, setFalling(1)"));
        #endif

        prince.clear();
        prince.setFalling(1);


        // Do we need to apply any horizontal adjustment?

        switch (prince.getX() % 12) {

            case 1:
            case 5:
            case 9:
            case 3:
                prince.push(Stance::Collide_Wall_M1_Start_End);
                break;

            case 2:
            case 6:
            case 10:
                prince.push(Stance::Collide_Wall_P0_Start_End);
                break;

            default: // case 7, 11
                prince.push(Stance::Collide_Wall_P1_Start_End);
                break;

            case 0:
            case 4:
            case 8:
                prince.push(Stance::Collide_Wall_P2_Start_End);
                break;

        }                    


        // Do we need to apply some vertical adjustment?
        
        uint8_t adj = (prince.getY() - 25) % 31;

        #if defined(POA_DEBUG) && defined(DEBUG_VERT_ADJ)
        DEBUG_PRINT(F("Vert AJD, prince.getY():"));
        DEBUG_PRINT(prince.getY());
        SDEBUG_PRINT(F(", Adj:"));
        DEBUG_PRINT(adj);
        #endif

        if (adj != 0) {

            adj = 31 - adj;
            adj = (adj - 1) * 5;

            uint24_t startPos = Constants::VertAdjustments + adj;
            FX::seekData(startPos);

            for (uint8_t i = adj; i < adj + 5; i++) {
                
                uint8_t adjustment = FX::readPendingUInt8();

                if (adjustment > 0) {

                    #if defined(POA_DEBUG) && defined(DEBUG_VERT_ADJ)
                    DEBUG_PRINT(F(", adjustment: "));
                    DEBUG_PRINT(adjustment);
                    SDEBUG_PRINT(F(", Base: "));
                    DEBUG_PRINT(Stance::Vert_Adjustment_1_Start_End);
                    #endif

                    prince.push(Stance::Vert_Adjustment_1_Start_End - 1 + adjustment);

                }

            }

            FX::readEnd();

        }

        #if defined(POA_DEBUG) && defined(DEBUG_VERT_ADJ)
        DEBUG_PRINTLN(F(" "));
        #endif

    }


    // Open exit door ?

    {

        Item &item = level.getItem(Constants::Item_ExitDoor);

        if (item.itemType == ItemType::ExitDoor_SelfOpen && item.data.exitDoor.position == 0) {

            int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x);
            int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y);

            if (tileXIdx >= item.data.exitDoor.left && tileXIdx <= item.data.exitDoor.right && item.data.location.y == tileYIdx) {

                item.data.exitDoor.direction = Direction::Up;

            }

        }

    }


    // Is the prince dead?

    if (prince.getStance() == Stance::Falling_Dead_3_End || prince.getStance() == Stance::Falling_Dead_Blade_2_End) {

        if (justPressed & A_BUTTON) {

            if (!gamePlay.isGameOver()) {

                gamePlay.gameState = GameState::Game_StartLevel;

            }
            else {

                gamePlay.gameState = GameState::Title;
                cookie.setMode(TitleScreenMode::TimeOut);

                #ifndef SAVE_MEMORY_SOUND
                setSound(SoundIndex::OutOfTime);
                #endif

                setTitleFrame(TitleFrameIndex::TimeOut_PoP_Frame);

                #ifndef SAVE_MEMORY_OTHER
                fadeEffect.reset();
                #endif

            }

        }

    }



    // Render scene ..

    render(sameLevelAsPrince);
    
    #ifndef SAVE_MEMORY_OTHER
    if (gamePlay.gameState == GameState::Menu) {
        renderMenu();
    }
    #endif

    #if defined(POA_DEBUG) && defined(DEBUG_ONSCREEN_DETAILS)
    font3x5.setTextColor(0);
    arduboy.fillRect(0, 0, 128, 7);
    font3x5.setCursor(0, 0);
    font3x5.print(F("St"));
    font3x5.print(prince.getStance());
    font3x5.print(F(" px"));
    font3x5.print(prince.getX());
    font3x5.print(F(" x"));
    font3x5.print(level.coordToTileIndexX((level.getXLocation() * Constants::TileWidth) + prince.getX()));
    font3x5.print(F(" "));
    font3x5.print((level.getXLocation() * Constants::TileWidth) + prince.getX());
    font3x5.print(F(" y"));
    font3x5.print(level.coordToTileIndexY((level.getYLocation() * Constants::TileHeight) + prince.getY()));
    font3x5.print(F(" "));
    font3x5.print(prince.getY());
    font3x5.print(F(" D"));
    font3x5.print(level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX()));
    #endif


    #if defined(POA_DEBUG) && defined(DEBUG_ONSCREEN_DETAILS_MIN)
    font3x5.setTextColor(0);
    font3x5.setCursor(1, 0);
    arduboy.fillRect(0, 0, 13, 7);
    font3x5.print(F("D"));
    font3x5.print(level.distToEdgeOfTile(prince.getDirection(),  (level.getXLocation() * Constants::TileWidth) + prince.getX()));
    #endif

}


void moveBackwardsWithSword(Prince & prince) { 

    if (level.canMoveForward(prince, Action::Step, prince.getOppositeDirection(), Constants::OppositeDirection_Offset * 2)) {

        prince.clear();
        prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);
        prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End);

    }
    else if (level.canMoveForward(prince, Action::SmallStep, prince.getOppositeDirection(), Constants::OppositeDirection_Offset)) {

        prince.clear();
        prince.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);

    }

}


void moveBackwardsWithSword(BaseEntity entity, BaseStack stack) { 

    if (level.canMoveForward(entity, Action::SwordStep2, entity.getOppositeDirection(), Constants::OppositeDirection_Offset)) {

        stack.clear();
        stack.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);
        stack.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End);

        if (level.canMoveForward(entity, Action::SwordStep, entity.getOppositeDirection(), Constants::OppositeDirection_Offset)) {

            stack.clear();
            stack.pushSequence(Stance::Sword_Step_Back_1_Start, Stance::Sword_Step_Back_3_End, Stance::Sword_Normal);

        }

    }

}

#line 1 "/Users/simonholmes/projects/PrinceOfArabia_CH/PrinceOfArabia_Render.ino"
#include "src/platform/Arduboy2.h"   
#include "src/platform/ArduboyFX.h"  

#include "src/utils/Constants.h"
#include "src/utils/Stack.h"
#include "src/entities/Entities.h"


// The tiles drawn: the room's three rows and ten columns, with the edges of
// the rooms around it that the CHGame's taller screen has room for (row -1
// above, row 3 below, a sliver of columns -1 and 10 at the sides) where the
// level has them.

static uint8_t tileRowFirst, tileRowEnd;
static int8_t tileColFirst, tileColLast;

static void setTileBounds() {

    tileRowFirst = (level.getYLocation() > 0) ? 0 : 1;
    tileRowEnd = (level.getYLocation() + 3 < level.getHeight()) ? 5 : 4;
    tileColFirst = (level.getXLocation() > 0) ? -1 : 0;
    tileColLast = (level.getXLocation() + 10 < level.getWidth()) ? 10 : 9;

}

void render(bool sameLevelAsPrince) {

    // The whole room stays on the screen: the origin takes the Arduboy's
    // scroll (yOffset) back out.

    CH::setLayout(CH::Layout::Game, level.getYOffset());
    setTileBounds();


    // Draw background and collapsed tiles ..

    for (uint8_t y = tileRowFirst; y < tileRowEnd; y++) {

        for (int8_t x = tileColLast; x >= tileColFirst; x--) {

            int8_t bgTile = level.getTile(Layer::Background, x, y - 1, TILE_NONE);
            int16_t yCoord = (y * Constants::TileHeight) - level.getYOffset() - Constants::TileHeight + Constants::ScreenTopOffset;

            switch (bgTile) {

                case 0 ... 123:
                   FX::drawBitmap(x * Constants::TileWidth, yCoord, Images::Tiles_Dungeon, bgTile, dbmMasked);
                   break;

                case 124:
                case 127:
                   FX::drawBitmap(x * Constants::TileWidth, yCoord, Images::Tiles_Dungeon_Torch, (arduboy.getFrameCount(15, (x + 2)) / 5), dbmNormal);
                   break;

            }
            
            // Draw foreground, collapsed tiles ..

            int8_t fgTile = level.getTile(Layer::Foreground, x, y - 1, TILE_NONE);

            if      (fgTile == Constants::Tile_CollapsedTile_Full) FX::drawBitmap(x * Constants::TileWidth, yCoord, Images::Tile_Dungeon_97, 0, dbmMasked);
            else if (fgTile == Constants::Tile_CollapsedTile_Half) FX::drawBitmap(x * Constants::TileWidth, yCoord, Images::Tile_Dungeon_98, 0, dbmMasked);

        }

    }


    // Draw items ..

    for (uint8_t i = 0; i < Constants::Items_Count; i++) {

        Item &item = level.getItem(i);
        int16_t xLoc = (item.data.location.x - level.getXLocation()) * Constants::TileWidth;
        int16_t yLoc = ((item.data.location.y - level.getYLocation()) * Constants::TileHeight) - level.getYOffset() + Constants::ScreenTopOffset;

        //if (item.itemType != ItemType::None) {

            switch (item.itemType) {

                case ItemType::Sword:
                    FX::drawBitmap(xLoc + 1, yLoc + 20, Images::Sword, 0, dbmMasked);
                    break;

                case ItemType::Spikes:

                    if (item.data.spikes.imageType == 1) {
                        FX::drawBitmap(xLoc, yLoc + 14, Images::Spikes_BG_Full, item.data.spikes.position, dbmMasked);
                    }
                    else {
                        FX::drawBitmap(xLoc, yLoc + 14, Images::Spikes_BG_Half, item.data.spikes.position, dbmMasked);
                    }
                    break;

                case ItemType::Blade:

                    if (item.data.blade.position <= 5) {
                        FX::drawBitmap(xLoc, yLoc, Images::Blades, abs(item.data.blade.position), dbmMasked);

                        #ifndef SAVE_MEMORY_SOUND
                            if (xLoc > 0 && xLoc < 128 && yLoc >= 0 && yLoc < 63 && item.data.blade.position == 4) {
                                setSound(SoundIndex::ChopChop);
                            }
                        #endif 

                    }
                    break;

                case ItemType::Skeleton:
                    FX::drawBitmap(xLoc + 5, yLoc + 14, Images::Skeleton, 0, dbmMasked);
                    break;

                case ItemType::ExitDoor_SelfOpen:
                case ItemType::ExitDoor_ButtonOpen:
                    FX::drawBitmap(xLoc + 1, yLoc - 14, Images::ExitDoors, item.data.exitDoor.position, dbmNormal);
                    break;

                case ItemType::Gate:
                case ItemType::Gate_StayClosed:
                case ItemType::Gate_StayOpen:
                    FX::drawBitmap(xLoc - 5, yLoc, Images::Gates, item.data.gate.position, dbmMasked);
                    break;

                case ItemType::EntryDoor:
                    FX::drawBitmap(xLoc + 7, yLoc - 14, Images::ExitDoors, 1, dbmNormal);
                    break;

                case ItemType::EntryDoor_Cropped:
                    FX::drawBitmap(xLoc + 1, yLoc - 14, Images::ExitDoors, Images::ExitDoorsFrames - 1, dbmNormal);
                    break;

                case ItemType::EntryDoor_HalfTileLeft:
                    FX::drawBitmap(xLoc + 1, yLoc - 14, Images::ExitDoors, 1, dbmNormal);
                    break;

                case ItemType::CollapsingFloor:
                    FX::drawBitmap(xLoc, yLoc + item.data.collapsingFloor.distanceFallen, Images::CollapsingFloors, item.data.collapsingFloor.frame, dbmMasked);
                    break;

                case ItemType::CollpasedFloor:
                    FX::drawBitmap(xLoc, yLoc + 18, Images::CollapsedFloor, 0, dbmMasked);
                    break;

                case ItemType::Potion_Small:
                    FX::drawBitmap(xLoc + 6, yLoc + 10, Images::Potions_Small, item.data.potion.frame, dbmMasked);
                    break;

                case ItemType::Potion_Large:
                    FX::drawBitmap(xLoc + 6, yLoc + 10, Images::Potions_Large, item.data.potion.frame, dbmMasked);
                    break;

                case ItemType::Potion_Poison:
                    FX::drawBitmap(xLoc + 6, yLoc + 10, Images::Potions_Poison, item.data.potion.frame, dbmMasked);
                    break;

                case ItemType::Potion_Float:
                    FX::drawBitmap(xLoc + 6, yLoc + 10, Images::Potions_Float, item.data.potion.frame, dbmMasked);
                    break;

                case ItemType::Mirror:

                    if (item.data.mirror.status == Status::Active) {

                        bool showShadow = false;

                        uint8_t mirrorX = level.coordToTileIndexX(xLoc) + level.getXLocation();
                        uint8_t mirrorY = level.coordToTileIndexY(yLoc) + level.getYLocation();
                        
                        int8_t princeX = level.coordToTileIndexX(prince.getPosition().x);
                        int8_t princeY = level.coordToTileIndexY(prince.getPosition().y);

                        #ifndef SAVE_MEMORY_ENEMY

                            if ((princeX == mirrorX || princeX == mirrorX + 1) && princeY == mirrorY && enemy.getStatus() == Status::Dormant_ActionReady) {

                                showShadow = true;

                            }

                        #endif

                        FX::drawBitmap(xLoc, yLoc, Images::Mirrors, showShadow, dbmNormal);
                        
                    }
                    break;

                case ItemType::FloorButton1:
                case ItemType::FloorButton_NoEdgeTile:
                case ItemType::FloorButton3_UpOnly:
                case ItemType::ExitDoor_Button:
                case ItemType::Mirror_Button:
                    FX::drawBitmap(xLoc, yLoc, Images::FloorButtons_0and1, item.data.floorButton.frame, dbmMasked);
                    break;

                case ItemType::ExitDoor_Button_Cropped:
                    FX::drawBitmap(xLoc, yLoc, Images::FloorButtons_2, item.data.floorButton.frame, dbmMasked);
                    break;

                case ItemType::FloorButton2:
                case ItemType::FloorButton4:
                case ItemType::FloorButton3_DownOnly:
                    FX::drawBitmap(xLoc - item.data.floorButton.frame, yLoc + item.data.floorButton.frame, Images::FloorButtons_0and1, item.data.floorButton.frame + 2, dbmMasked);
                    break;

                case ItemType::AppearingFloor:
                    if (item.data.appearingFloor.visible) {
                        FX::drawBitmap(xLoc, yLoc, Images::FloorButtons_0and1, 1, dbmMasked);
                    }
                    break;

                case ItemType::DecorativeDoor:
                    FX::drawBitmap(xLoc, yLoc - 21, Images::DecorativeDoor, 0, dbmNormal);
                    break;

                default: break;

            }

        //}

    }


    // Draw enemy ..

    #ifndef SAVE_MEMORY_ENEMY

        if (enemy.getStatus() == Status::Active) {
                
            uint16_t stance = enemy.getStance();
            uint8_t imageIndex = getImageIndexFromStance(stance);

            if (imageIndex != 0) {

                #if defined(POA_DEBUG) && defined(DEBUG_PRINCE_RENDERING)
                DEBUG_PRINT(F("Stance: "));
                DEBUG_PRINT(prince.getStance());
                DEBUG_PRINT(F(", ImageIndex: "));
                DEBUG_PRINTLN(imageIndex);
                #endif

                int16_t xCoord = enemy.getXImage() - (level.getXLocation() * Constants::TileWidth);
                int16_t yCoord = enemy.getYImage() - (level.getYLocation() * Constants::TileHeight)- level.getYOffset() + Constants::ScreenTopOffset;
                uint24_t imagePos = 0;

                switch (enemy.getEnemyType()) {

                    case EnemyType::Guard:
                        imagePos = (enemy.getDirection() == Direction::Left ? Images::Enemy_Left : Images::Enemy_Right);
                        break;

                    case EnemyType::Skeleton:
                        imagePos = (enemy.getDirection() == Direction::Left ? Images::Skeleton_Left : Images::Skeleton_Right);
                        break;

                    case EnemyType::Mirror:
                    case EnemyType::MirrorAttackingL12:
                    case EnemyType::MirrorAfterChallengeL12:
                        imagePos = (enemy.getDirection() == Direction::Left ? Images::Mirror_Left : Images::Mirror_Right);
                        break;

                    default:
                        break;

                }
                    
                FX::drawBitmap(xCoord, yCoord, imagePos, imageIndex - 1, dbmMasked);
                
            }

        }

    #endif


    // Draw prince ..

    uint16_t stance = prince.getStance();
    uint8_t imageIndex = getImageIndexFromStance(stance);

    if (imageIndex != 0) {

        #if defined(POA_DEBUG) && defined(DEBUG_PRINCE_RENDERING)
        DEBUG_PRINT(F("Stance: "));
        DEBUG_PRINT(prince.getStance());
        DEBUG_PRINT(F(", ImageIndex: "));
        DEBUG_PRINTLN(imageIndex);
        #endif

        int16_t yCoord = prince.getYImage() - level.getYOffset() + Constants::ScreenTopOffset;
        uint24_t princeImage = Images::Prince_Right;

        if (prince.getDirection() == Direction::Left) {
            
            princeImage = Images::Prince_Left;
            
        }

        FX::drawBitmap(prince.getXImage(), yCoord, princeImage, imageIndex - 1, dbmMasked);
    }



    // Draw items ..

    for (uint8_t i = 0; i < Constants::Items_Count; i++) {

        Item &item = level.getItem(i);
        int16_t xLoc = (item.data.location.x - level.getXLocation()) * Constants::TileWidth;
        int16_t yLoc = ((item.data.location.y - level.getYLocation()) * Constants::TileHeight) - level.getYOffset() + Constants::ScreenTopOffset;

        //if (item.itemType != ItemType::None) {

            switch (item.itemType) {

                case ItemType::Spikes:

                    if (item.data.spikes.imageType == 1) {
                        FX::drawBitmap(xLoc, yLoc + 14, Images::Spikes_FG_Full, item.data.spikes.position, dbmMasked);
                    }
                    else {
                        FX::drawBitmap(xLoc, yLoc + 14, Images::Spikes_FG_Half, item.data.spikes.position, dbmMasked);
                    }

                    break;

                case ItemType::Blade:

                    if (item.data.blade.position <= 5) {
                        FX::drawBitmap(xLoc, yLoc, Images::Blades, abs(item.data.blade.position) + 6, dbmMasked);
                    }

                    break;

                default: break;

            }

        //}

    }


    // Draw Mouse?

    if (gamePlay.level == 8 && level.getXLocation() == 40 && level.getYLocation() == 3) {

        int8_t x = -20;
        uint8_t image = 0;

        switch (mouse.counter) {

            case 1 ... 70:
                x = 120 - (mouse.counter / 2);
                break;

            case 71 ... 80:
                x = 86;
                image = 2;
                break;

            case 81 ... 141:
                x = 50 + (mouse.counter / 2);
                image = 1;
                break;
                
        }

        FX::drawBitmap(x, 14, Images::Mouse, image, dbmMasked);


    }


    // Draw foreground ..

    for (uint8_t y = tileRowFirst; y < tileRowEnd; y++) {

        for (int8_t x = tileColLast; x >= tileColFirst; x--) {

            int8_t fgTile = level.getTile(Layer::Foreground, x, y - 1, TILE_NONE);
            int16_t yCoord = (y * Constants::TileHeight) - level.getYOffset() - Constants::TileHeight + Constants::ScreenTopOffset;

            if (fgTile >= 0) {

                switch (fgTile) {

                    case Constants::Tile_CollapsedTile_Full:
                        break;

                    case Constants::Tile_CollapsedTile_Half:
                        FX::drawBitmap(x * Constants::TileWidth, yCoord, Images::Tile_Dungeon_98_FG, 0, dbmMasked);
                        break;

                    default:
                        FX::drawBitmap(x * Constants::TileWidth, yCoord, Images::Tiles_Dungeon, fgTile, dbmMasked);
                        break;

                }

            }

        }

    }


    // Draw edge tiles ..

    for (uint8_t i = 0; i < Constants::Items_Count; i++) {

        Item &item = level.getItem(i);
        int16_t xLoc = (item.data.location.x - level.getXLocation()) * Constants::TileWidth;
        int16_t yLoc = ((item.data.location.y - level.getYLocation()) * Constants::TileHeight) - level.getYOffset() + Constants::ScreenTopOffset;

        //if (item.itemType != ItemType::None) {

            switch (item.itemType) {

                // case ItemType::CollapsingFloor:
                //     FX::drawBitmap(xLoc, yLoc + item.data.collapsingFloor.distanceFallen, Images::CollapsingFloors_FG, item.data.collapsingFloor.frame, dbmMasked);
                //     break;

                case ItemType::FloorButton1:
                case ItemType::FloorButton3_UpOnly:
                case ItemType::ExitDoor_Button:
                case ItemType::Mirror_Button:
                    FX::drawBitmap(xLoc, yLoc, Images::FloorButtons_0and1_FG, item.data.floorButton.frame, dbmMasked);
                    break;

                case ItemType::ExitDoor_Button_Cropped:
                    FX::drawBitmap(xLoc, yLoc, Images::FloorButtons_2_FG, item.data.floorButton.frame, dbmMasked);
                    break;

                case ItemType::FloorButton2:
                case ItemType::FloorButton4:
                case ItemType::FloorButton3_DownOnly:
                    FX::drawBitmap(xLoc - item.data.floorButton.frame, yLoc + item.data.floorButton.frame, Images::FloorButtons_0and1_FG, item.data.floorButton.frame + 2, dbmMasked);
                    break;

                default: break;

            }

        //}

    }


    // Draw flash ..

    {
        Flash &item = level.getFlash();
        int16_t xLoc = (item.x - level.getXLocation()) * Constants::TileWidth;
        int16_t yLoc = ((item.y - level.getYLocation()) * Constants::TileHeight) - level.getYOffset() + Constants::ScreenTopOffset;

        if (item.frame > 0 && item.frame < 5) {

            FX::drawBitmap(xLoc - 3, yLoc + 12, Images::Flashes, item.frame - 1, dbmMasked);

        }
    
    }


    // The HUD (along the bottom; the Arduboy's was a column on the right) ..

    renderHUD(sameLevelAsPrince);


    // Time remaining popup ..

    {

        uint8_t y = 0;

        switch (prince.getY()) {

            case 25:
                y = 48;
                break;

            case 56:
            case 87:
                y = 1;
                break;

        }

        switch (gamePlay.timeRemaining) {

            case 1 ... 80:
                FX::drawBitmap(23, y, Images::TimeRemaining, 0, dbmMasked);
                renderNumber_Upright(29, y + 5, gamePlay.timer_Min);
                break;

        }
    
    }


    // press A ..

    Sign sign = level.getSign();

    if (sign.counter == 1) {

        //uint24_t signImage = Images::PressA;
        //
        //if (sign.type == SignType::GameOver) {
        //
        //    signImage = Images::GameOver;
        //
        //}

        FX::drawBitmap(24, sign.y, Images::PressA, 0, dbmMasked);

    }

}


// The HUD's row: the prince's health on the left, the sword and float
// potion if he has them, the time left (minutes : seconds), and the health of
// the enemy he is facing on the right.

void renderHUD(bool sameLevelAsPrince) {

    CH::setOrigin(0, CH::HudY);
    CH::setClip(0, CH::HudY, WIDTH, CH::HudY + 11);

    constexpr uint8_t IconY = 3;
    uint8_t x = 4;

    for (uint8_t i = 0; i < prince.getHealthMax(); i++) { 

        FX::drawBitmap(x, IconY, CHImages::HUD_Health, prince.getHealth() <= i, dbmNormal);
        x = x + 4;

    }

    x = x + 3;

    if (prince.getSword()) {
        FX::drawBitmap(x, IconY, Images::Sword_HUD, 0, dbmNormal);
        x = x + 7;
    }

    if (prince.getPotionFloat()) {
        FX::drawBitmap(x, IconY, CHImages::HUD_Float, 0, dbmNormal);
    }

    renderNumber_Upright(60, IconY, gamePlay.timer_Min);
    CH::pixel(68, CH::HudY + IconY + 1, Palettes::Colour::Cream);
    CH::pixel(68, CH::HudY + IconY + 3, Palettes::Colour::Cream);
    renderNumber_Upright(70, IconY, gamePlay.timer_Sec);

    #ifndef SAVE_MEMORY_ENEMY

        uint8_t enemyHealth = enemy.getHealth();

        if (enemy.getStatus() != Status::Dormant && sameLevelAsPrince && enemyHealth != 0) {

            for (uint8_t i = 0; i < enemy.getHealthMax(); i++) {

                FX::drawBitmap(121 - (i * 4), IconY, CHImages::HUD_Health, enemyHealth <= i, dbmNormal);
                
            }

        }

    #else

        (void)sameLevelAsPrince;

    #endif

    CH::setLayoutOrigin();

}


void renderMenu() {

    #ifndef SAVE_MEMORY_OTHER

        // On the right of the screen (the Arduboy's edge), halfway down the room.

        CH::setOrigin(0, (CH::ViewHeight - Images::MenuHeight) / 2);
    
        uint16_t data = getMenuData(MenuRenderDataTable);
        uint8_t imageIdx = (data >> 8);
        uint8_t cursorY  = (data);
        FX::drawBitmap(menu.x, 0, Images::Menu, imageIdx, dbmNormal);
        FX::drawBitmap(menu.x + 3, cursorY, Images::Sword_Cursor, 0, dbmNormal);

        renderNumber(menu.x + 27, 3, gamePlay.level);
        renderNumber(menu.x + 7, 13, gamePlay.timer_Min);
        renderNumber(menu.x + 24, 13, gamePlay.timer_Sec);

        CH::setLayoutOrigin();

    #endif

}


void renderNumber(uint8_t x, uint8_t y, uint8_t number) {

    FX::drawBitmap(x, y, Images::Numbers, number, dbmNormal);

}

void renderNumber_Small(uint8_t x, uint8_t y, uint8_t number) {

    FX::drawBitmap(x, y, Images::Numbers_Small, number, dbmNormal);

}

void renderNumber_Upright(uint8_t x, uint8_t y, uint8_t number) {

    FX::drawBitmap(x, y, Images::Numbers_Upright, number, dbmNormal);

}

void renderTorches(uint8_t x1, uint8_t x2, uint8_t y) {

    uint8_t frame = arduboy.getFrameCount(15) / 5;
    FX::drawBitmap(x1, y, Images::Torches, frame, dbmMasked);
    FX::drawBitmap(x2, y, Images::Torches, frame, dbmMasked);

}


#line 1 "/Users/simonholmes/projects/PrinceOfArabia_CH/PrinceOfArabia_SplashScreen.ino"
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

#line 1 "/Users/simonholmes/projects/PrinceOfArabia_CH/PrinceOfArabia_Title.ino"
#include "src/platform/Arduboy2.h"
#include "PrinceOfArabia_CutScene.h"



void setTitleFrame(TitleFrameIndex index) {

    #if defined (POP_OR_POA)
        uint8_t idx = 2 * static_cast<uint8_t>(index) + (cookie.pop & 1);
    #elif defined (POP_ONLY)
        uint8_t idx = 2 * static_cast<uint8_t>(index) + 1;
    #elif defined (POA_ONLY)
        uint8_t idx = 2 * static_cast<uint8_t>(index);
    #endif

    FX::seekDataArray(TitleFrameIndexTable, idx, 0, 3 + sizeof(uint8_t));     // a 24-bit address (uint24_t is 32 bits here) and a repeat count
    uint32_t data = FX::readPendingLastUInt32();
    FX::setFrame((uint24_t)(data >> 8), (uint8_t)data);

}

void title_Init() {

    uint8_t frameIndex = 0;

    if (cookie.hasSavedScore)   frameIndex = frameIndex + 1;
    if (cookie.hasSavedLevel)   frameIndex = frameIndex + 2;

    gamePlay.gameState = GameState::Title;
    cookie.setMode(TitleScreenMode::Main);         // CHGame: the logo, the palace and the menu all fit, so no Intro slide-in
    titleScreenVars.reset(frameIndex);

}

void saveSoundState() {

    arduboy.audio.saveOnOff();   // kept with the saved game (src/platform/Save.cpp)

}

// ----------------------------------------------------------------------------
//  Handle state updates .. 
//
void title() { 

    auto justPressed = arduboy.justPressedButtons();

    uint8_t frameIndex = 0;

    if (cookie.hasSavedScore)   frameIndex = frameIndex + 1;
    if (cookie.hasSavedLevel)   frameIndex = frameIndex + 2;

    #ifdef POP_OR_POA
    auto pressed = arduboy.pressedButtons();
    #endif

    #ifdef DEBUG_CUT_SCENES

        if (justPressed & B_BUTTON && cookie.getMode() != TitleScreenMode::CutScene_7_PlayGame) {

            //setRenderChamberBG();
            cookie.setMode(TitleScreenMode::CutScene_7_Transition);

            Invader_General &general = level.getItem(Constants::Invaders_General).data.invader_General;
            general.y = 0;

        }

    #endif

    if (cookie.getMode() == TitleScreenMode::Main) {

        #ifdef DEBUG_LEVELS

            auto pressed = arduboy.pressedButtons();

            if ((justPressed & UP_BUTTON) && (pressed & A_BUTTON) && (startLevel < MAX_LEVEL)) {

                startLevel++;

            }

            if ((justPressed & DOWN_BUTTON) && (pressed & A_BUTTON) && (startLevel > 1)) {

                startLevel--;

            }

        #endif


        // Switch between POP and POA ..

        #ifdef POP_OR_POA
        if (pressed & (LEFT_BUTTON | RIGHT_BUTTON)) {

            titleScreenVars.counter++;

            if (titleScreenVars.counter == 96) {

                cookie.pop = !cookie.pop;

                #ifdef SAVE_TO_FX

                    FX::saveGameState((uint8_t*)&cookie, sizeof(cookie));

                #else

                    EEPROM_Utils::saveCookie(cookie);

                #endif

            }

            pressed = 0;

        }
        else {
            titleScreenVars.counter = 0;
        }
        #endif


        // Move cursor ..

        FX::seekDataArray(Title_Select_Option, frameIndex, (uint8_t)titleScreenVars.option * 2, 8);
        uint16_t options = FX::readPendingLastUInt16();

        if (justPressed & LEFT_BUTTON) {

            titleScreenVars.option = (TitleScreenOptions)(options >> 8);
        }

        if (justPressed & RIGHT_BUTTON) {

            titleScreenVars.option =  (TitleScreenOptions)(options);
        }

        if (justPressed & B_BUTTON) {

            arduboy.audio.toggle();
            saveSoundState();

        }

    }

    #ifdef DEBUG_CUT_SCENES
    if (justPressed & (A_BUTTON)) {
    #else
    if ((justPressed & A_BUTTON) || (justPressed & B_BUTTON)) {
    #endif
    
        switch (cookie.getMode()) {

            case TitleScreenMode::Main:

                if (justPressed & B_BUTTON) break; // B button controls sound on main
                switch (titleScreenVars.option) {

                    #ifdef SAVE_MEMORY_OTHER
                        case TitleScreenOptions::Play:

                            gamePlay.gameState = GameState::Game_Init;

                            break;

                    #else

                        case TitleScreenOptions::Play:

                            #ifndef SAVE_MEMORY_SOUND
                                setSound(SoundIndex::Seque);
                            #endif

                            prince.setHealth(3);
                            prince.setHealthMax(3);

                            cookie.setMode(TitleScreenMode::IntroGame_1A);
                            setTitleFrame(TitleFrameIndex::IntroGame_1A_Frame);

                            break;

                        case TitleScreenOptions::Resume:

                            #ifdef SAVE_TO_FX

                                loadCookie();

                            #else

                                EEPROM_Utils::loadCookie(cookie);

                            #endif
                            
                            gamePlay.gameState = GameState::Game;
                            fadeEffect.reset();
                            titleScreenVars.counter = 16;
                            menu.init();

                            #ifndef SAVE_MEMORY_SOUND
                                sound.noTone();
                            #endif

                            return;

                        case TitleScreenOptions::Credits:

                            cookie.setMode(TitleScreenMode::Credits);
                            setTitleFrame(TitleFrameIndex::Credits_PoP);

                            break;

                        case TitleScreenOptions::High:

                            cookie.setMode(TitleScreenMode::High);
                            setTitleFrame(TitleFrameIndex::High_PoP_Frame);

                            break;

                    #endif

                    default: break;

                }

                break;

        #ifndef SAVE_MEMORY_OTHER

            case TitleScreenMode::Credits:

                #ifdef DEBUG_CUT_SCENES
                if (justPressed & (A_BUTTON)) {
                #else
                if (justPressed & (A_BUTTON | B_BUTTON)) {
                #endif

                #ifndef SAVE_MEMORY_SOUND
                    setSound(SoundIndex::Theme);
                #endif

                }

                [[fallthrough]];


            case TitleScreenMode::High:
            case TitleScreenMode::TimeOut:

                #ifdef DEBUG_CUT_SCENES
                if (justPressed & (A_BUTTON)) {
                #else
                if (justPressed & (A_BUTTON | B_BUTTON)) {
                #endif

                    cookie.setMode(TitleScreenMode::Main);
                    setTitleFrame((TitleFrameIndex)((uint8_t)TitleFrameIndex::Main_Game_PoP_Frame_NC + frameIndex));    // CHGame: no slide up to the menu
                    
                    #ifndef SAVE_MEMORY_SOUND
                        setSound(SoundIndex::Theme);
                    #endif

                }

                break;

            case TitleScreenMode::IntroGame_1A:

                #ifndef SAVE_MEMORY_SOUND
                    setSound(SoundIndex::Seque);
                #endif

                cookie.setMode(TitleScreenMode::IntroGame_1B);
                gamePlay.gameState = GameState::Game_Init; 
 
                break;

            case TitleScreenMode::CutScene_1:

                cookie.setMode(TitleScreenMode::IntroGame_1B);
                gamePlay.gameState = GameState::Game_Init; 
 
                break;

            case TitleScreenMode::IntroGame_1B:
 
                gamePlay.gameState = GameState::Game_Init; 
                break;

            case TitleScreenMode::CutScene_2:
            case TitleScreenMode::CutScene_3:
            case TitleScreenMode::CutScene_4:
            case TitleScreenMode::CutScene_5:
            case TitleScreenMode::CutScene_6:
            case TitleScreenMode::CutScene_7_Hint:
            case TitleScreenMode::CutScene_8:

                gamePlay.gameState = GameState::Game_StartLevel; 
                break;

            #ifndef SAVE_MEMORY_INVADER

                case TitleScreenMode::CutScene_7_PlayGame:

                    if (justPressed & (A_BUTTON)) {

                        cookie.setMode(TitleScreenMode::CutScene_7_PlayGame);
                        gamePlay.gameState = GameState::Game_StartLevel; 
                        arduboy.setFrameRate(Constants::FrameRate);
                    }
                    
                    break;

            #endif

            //case TitleScreenMode::CutScene_End:
            //
            //    gamePlay.gameState = GameState::Title_Init;
            //    break;

        #endif

            default: break;

        }
        
    }


    // Render ..

    // CHGame: the title menu shows the logo above the whole palace, and the
    // scrolling text and the credits run from row 116 up to row 12 (see CHPlatform.h).
    switch (cookie.getMode()) {
        case TitleScreenMode::Main:             CH::setLayout(CH::Layout::TitleMenu);  break;
        case TitleScreenMode::Credits:
        case TitleScreenMode::IntroGame_1A:
        case TitleScreenMode::IntroGame_1B:
        case TitleScreenMode::IntroGame_End:    CH::setLayout(CH::Layout::TextScroll); break;
        default:                                CH::setLayout(CH::Layout::Letterbox);  break;
    }

    switch (cookie.getMode()) {

        case TitleScreenMode::Intro:

            if (!FX::drawFrame()) {

                setTitleFrame((TitleFrameIndex)((uint8_t)TitleFrameIndex::Intro_Last_PoP_Frame_NC + frameIndex));

                if (justPressed) {
                    
                    cookie.setMode(TitleScreenMode::Main);
                    setTitleFrame((TitleFrameIndex)((uint8_t)TitleFrameIndex::Main_PoP_Frame_NC + frameIndex));

                }

            }
            break;
        
        case TitleScreenMode::Main:

            if (!FX::drawFrame()) {

                setTitleFrame((TitleFrameIndex)((uint8_t)TitleFrameIndex::Main_Game_PoP_Frame_NC + frameIndex));
                FX::seekDataArray(Title_Cursor_XPos, frameIndex, (uint8_t)titleScreenVars.option, 4);
                uint8_t x = FX::readEnd();
                
                FX::drawBitmap(x, 57, Images::Title_Cursor, 0, dbmNormal);
                FX::drawBitmap(120, 56, Images::Title_SoundIcon, arduboy.audio.enabled(), dbmNormal);

            }

            #ifdef DEBUG_LEVELS

                FX::drawBitmap(116, 0, Images::LevelRect, 0, dbmNormal);
                renderNumber_Upright(118, 2, startLevel);

            #endif

            break;

        #ifndef SAVE_MEMORY_OTHER
            
            case TitleScreenMode::Credits:
            case TitleScreenMode::TimeOut:

                FX::drawFrame();
                break;
            
            case TitleScreenMode::High:
                
                FX::drawFrame();
                FX::drawBitmap(38, 38, Images::Numbers_Large, cookie.highMin, dbmNormal);
                FX::drawBitmap(68, 38, Images::Numbers_Large, cookie.highSec, dbmNormal);

                renderNumber_Upright(70, 59, cookie.highSaves / 100);
                renderNumber_Upright(78, 59, cookie.highSaves % 100);

                break;

            case TitleScreenMode::IntroGame_1A:

                if (!FX::drawFrame()) {

                    cookie.setMode(TitleScreenMode::CutScene_1);
                    setTitleFrame(TitleFrameIndex::CutScene_1_Frame);

                }

                break;

            case TitleScreenMode::CutScene_1:

                if (!FX::drawFrame()) {

                    cookie.setMode(TitleScreenMode::IntroGame_1B);
                    setTitleFrame(TitleFrameIndex::IntroGame_1B_Frame);

                }

                break;

            case TitleScreenMode::IntroGame_1B:

                if (!FX::drawFrame()) {
 
                    gamePlay.gameState = GameState::Game_Init; 

                }

                break;

            case TitleScreenMode::CutScene_2:
            case TitleScreenMode::CutScene_3:
            case TitleScreenMode::CutScene_4:
            case TitleScreenMode::CutScene_5:
            case TitleScreenMode::CutScene_6:
            case TitleScreenMode::CutScene_7_Hint:
            case TitleScreenMode::CutScene_8:

                if (!FX::drawFrame()) {

                    gamePlay.gameState = GameState::Game_StartLevel; 

                }

                break;

            case TitleScreenMode::CutScene_End:
                
                if (!FX::drawFrame()) {

                    cookie.setMode(TitleScreenMode::IntroGame_End);
                    setTitleFrame(TitleFrameIndex::IntroGame_End_PoP_Frame);

                    #ifndef SAVE_MEMORY_SOUND
                        setSound(SoundIndex::Ending);
                    #endif

                }

                break;

            case TitleScreenMode::IntroGame_End:

                if (!FX::drawFrame()) {

                    gamePlay.gameState = GameState::Title_Init; 

                }

                break;

            #ifndef SAVE_MEMORY_INVADER

                case TitleScreenMode::CutScene_7_Transition:

                    if (!FX::drawFrame()) {

                        level.loadItems(0, prince);
                        cookie.setMode(TitleScreenMode::CutScene_7_PlayGame);
                        arduboy.frameCount = 5;
                        arduboy.setFrameRate(66);                   // 60 on the Arduboy: 10% faster

                    }

                    break;

                case TitleScreenMode::CutScene_7_PlayGame:
                    
                    invader_PlayGame();
                    break;          

            #endif      

        #endif

        default: break;

    }

}

#line 1 "/Users/simonholmes/projects/PrinceOfArabia_CH/PrinceOfArabia_Utils.ino"
#include "src/utils/Arduboy2Ext.h"  
#include "src/platform/ArduboyFX.h"  

#include "src/utils/Constants.h"
#include "src/utils/Stack.h"
#include "src/entities/GamePlay.h"
#include "src/entities/Entities.h"


// Returns true if we just entered a new room.

bool testScroll(GamePlay &gamePlay, Prince &prince, Level &level) {

    bool result = false;


    // Have we scrolled to another screen ?

    if (prince.getY() - level.getYOffset() >= 56 + Constants::TileHeight) {

        if (gamePlay.level == 6 && level.getYLocation() == 6) {

            prince.clear();
            prince.push(Stance::Leave_Gate_14_End);
            level.setYLocation(12);

        }
        else {

            prince.incY(- Constants::TileHeight * 3);
            level.setYLocation(level.getYLocation() + 3);
            level.loadMap(gamePlay);
            level.setYOffset(0);
            level.setYOffsetDir(Direction::None);

            result = true;

        }

    }
    else if (static_cast<int8_t>(prince.getY() - level.getYOffset()) < 0) {

        prince.incY(Constants::TileHeight * 3);
        level.setYLocation(level.getYLocation() - 3);
        level.loadMap(gamePlay);
        level.setYOffset(Constants::TileHeight);
        level.setYOffsetDir(Direction::None);

        result = true;

    }
    else if (prince.getX() < 0) {

        prince.incX(Constants::TileWidth * Constants::ScreenWidthInTiles);
        level.setXLocation(level.getXLocation() - 10);
        level.loadMap(gamePlay);

        if (gamePlay.level == 13 && level.getXLocation() == 0 && level.getYLocation() == 0) {

            gamePlay.gameState = GameState::Title;
            cookie.setMode(TitleScreenMode::CutScene_End);



            // Has a new high score been set?  If so, save it.

            if ((cookie.highMin < gamePlay.timer_Min) ||
               ((cookie.highMin == gamePlay.timer_Min) && (cookie.highSec < gamePlay.timer_Sec))) {
                cookie.hasSavedScore = true;
                cookie.highMin = gamePlay.timer_Min;
                cookie.highSec = gamePlay.timer_Sec;
                cookie.highSaves = gamePlay.saves;
                cookie.hasSavedLevel = false;
                saveCookie(false);

            }

            #ifndef SAVE_MEMORY_SOUND
                setSound(SoundIndex::Victory);
            #endif

        }

        result = true;

    }
    else if (prince.getX() > Constants::TileWidth * Constants::ScreenWidthInTiles) {

        prince.incX(-Constants::TileWidth * Constants::ScreenWidthInTiles);
        level.setXLocation(level.getXLocation() + 10);
        level.loadMap(gamePlay);

        if (gamePlay.level == 8 && level.getXLocation() == 40 && level.getYLocation() == 3 && mouse.counter == 0) {

            mouse.exits++;

            if (mouse.exits > 2) {
                    
                Item gate = level.getItemByIndex(ItemType::Gate, ItemType::Gate_StayOpen, 6);

                if (gate.data.gate.position == 0) { 

                    mouse.counter = arduboy.randomLFSR(170, 240);     

                }

            }

        }

        result = true;

    }


    // Calculate screen offset ..

    if (prince.getYPrevious() <= 56 && prince.getY() > 56) {
        level.setYOffsetDir(Direction::Down);
    }
    else if (prince.getYPrevious() > 56 && prince.getY() <= 56) {
        level.setYOffsetDir(Direction::Up);
    }

    return result;

}

void pushSequence() {

    uint16_t s1 = FX::readPendingUInt16();
    uint16_t s2 = FX::readPendingUInt16();
    uint16_t s3 = FX::readPendingUInt16();

    if (s1 != Stance::None) {
        prince.pushSequence(s1, s2, s3);
    }

}

void processJump(uint24_t pos) {

    FX::seekData(pos);
    pushSequence();
    pushSequence();
    uint16_t collision = FX::readPendingUInt16();

    if (collision == 1) {
        prince.setIgnoreWallCollisions(true);
    }

    uint16_t counter = FX::readPendingLastUInt16();

    if (counter > 0) {
        prince.setHangingCounter(static_cast<uint8_t>(counter));
    }

}

void processRunJump(Prince &prince, Level &level, bool testEnemy) {

    RunningJumpResult jumpResult = RunningJumpResult::None;

    #ifndef SAVE_MEMORY_ENEMY

        if (testEnemy && enemy.getHealth() > 0) {

            int16_t xDelta = prince.getPosition().x - enemy.getPosition().x;

            if (xDelta > -30 && xDelta < 30) {

                if (enemy.getPosition().x < prince.getPosition().x && xDelta >= 0) goto goodToGo;         // Attempting to jump while running away to the right ..
                if (enemy.getPosition().x > prince.getPosition().x && xDelta <= 0) goto goodToGo;         // Attempting to jump while running away to the left ..

                prince.pushSequence(Stance::Run_Repeat_1_Start, Stance::Run_Repeat_4);
                return;

            }

        }

    #endif


    goodToGo:


    // Level 6 exit ..

    if (gamePlay.level == 6 && level.getXLocation() == 0) {

        jumpResult = level.canRunningJump(prince, Action::RunJump_Level6Exit);

    }
    else {

        jumpResult = level.canRunningJump(prince, Action::RunJump_Normal);

    }

    if (jumpResult != RunningJumpResult::KeepRunning) {
        
        uint24_t pos = RunningJumpStances + static_cast<uint24_t>(static_cast<uint16_t>(jumpResult) * 16);
        processJump(pos);

    }
    else {
        prince.pushSequence(Stance::Run_Repeat_5_Mid, Stance::Run_Repeat_8_End);
    }

}

void processStandingJump(Prince &prince, Level &level) {

    StandingJumpResult standingJumpResult = level.canStandingJump(prince);

    uint24_t pos = StandingJumpStances + static_cast<uint24_t>(static_cast<uint16_t>(standingJumpResult) * 16);
    processJump(pos);

}


void initFlash(Prince &prince, Level &level, FlashType flashType) {

    Flash &flash = level.getFlash();
    flash.frame = 7;
    flash.type = flashType;
    flash.x = level.coordToTileIndexX(prince.getX()) + level.getXLocation();
    flash.y = level.coordToTileIndexY(prince.getY()) + level.getYLocation(); 

}


void initFlash(Enemy &enemy, Level &level, FlashType flashType) {

    Flash &flash = level.getFlash();
    flash.frame = 5;
    flash.type = flashType;
    flash.x = level.coordToTileIndexX(enemy.getX());
    flash.y = level.coordToTileIndexY(enemy.getY()); 

}


uint8_t activateSpikes(Prince &prince, Level &level) {

    int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x);
    int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y);
    uint8_t itemIdx = level.getItem(ItemType::Spikes, tileXIdx, tileYIdx);


    // Withdraw spikes after a few second..

    if (itemIdx != Constants::NoItemFound) {

        Item &spikes = level.getItem(itemIdx);
        activateSpikes_Helper(spikes);

    }

    uint8_t itemIdx2 = level.getItem(ItemType::Spikes, tileXIdx - 1, tileYIdx);

    if (itemIdx2 != Constants::NoItemFound) {

        Item &spikes = level.getItem(itemIdx2);
        activateSpikes_Helper(spikes);

    }

    itemIdx2 = level.getItem(ItemType::Spikes, tileXIdx + 1, tileYIdx);

    if (itemIdx2 != Constants::NoItemFound) {

        Item &spikes = level.getItem(itemIdx2);
        activateSpikes_Helper(spikes);

    }

    return itemIdx;
    
}


void activateSpikes_Helper(Item &spikes) {

    if (spikes.data.spikes.closingDelay == 0) {
        spikes.data.spikes.closingDelay = Constants::SpikeClosingDelay;
    }

}


void pushJumpUp_Drop(Prince &prince) {

    prince.pushSequence(Stance::Jump_Up_Drop_A_1_Start, Stance::Jump_Up_Drop_A_5_End, Stance::Upright);
    prince.pushSequence(Stance::Jump_Up_A_1_Start, Stance::Jump_Up_A_14_End);

}


bool leaveLevel(Prince &prince, Level &level) {

    int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x);
    int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y);

    Item &exitGate = level.getItem(Constants::Item_ExitDoor);


    // Are we close to the exist gate?  If so, exit scene ..

    if (tileXIdx == exitGate.data.location.x - 1 && tileYIdx == exitGate.data.location.y && exitGate.data.exitDoor.direction == Direction::Up) {

        switch (prince.getDirection()) {

            case Direction::Left:

                prince.pushSequence(Stance::Standing_Turn_1_Start, Stance::Standing_Turn_5_End, Stance::Upright_Turn);
                break;

            case Direction::Right:

                prince.pushSequence(Stance::Leave_Gate_01_Start, Stance::Leave_Gate_14_End);
                    
                switch (level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX())) {

                    case 2:
                        prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End);
                        break;

                    case 6:
                        prince.pushSequence(Stance::Single_Step_2, Stance::Single_Step_8_End);
                        break;

                    case 10:
                        prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End);
                        prince.pushSequence(Stance::Single_Step_2, Stance::Single_Step_8_End);
                        break;

                    default: break;

                }

                return true;

            default: break;

        }

        return true;

    }
    else if (tileXIdx == exitGate.data.location.x && tileYIdx == exitGate.data.location.y && exitGate.data.exitDoor.direction == Direction::Up) {

        prince.pushSequence(Stance::Standing_Turn_1_Start, Stance::Standing_Turn_5_End, Stance::Upright_Turn);

        switch (prince.getDirection()) {

            case Direction::Left:
                    
                switch (level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX())) {

                    case 6:
                        prince.pushSequence(Stance::Small_Step_1_Start, Stance::Small_Step_6_End);
                        break;

                    case 10:
                        prince.pushSequence(Stance::Single_Step_1_Start, Stance::Single_Step_8_End);
                        break;

                    default: break;

                }

                break;

            case Direction::Right:

                prince.pushSequence(Stance::Leave_Gate_01_Start, Stance::Leave_Gate_14_End);
                    
                switch (level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX())) {

                    case 2:
                        prince.pushSequence(Stance::Single_Step_8_End, Stance::Single_Step_1_Start);
                        break;

                    case 6:
                        prince.pushSequence(Stance::Small_Step_6_End, Stance::Small_Step_1_Start);
                        break;

                    default: break;

                }

                break;

            default: break;
            
        }

        return true;

    }

    return false;

}


void pushDead(Prince &entity, Level &level, GamePlay &gamePlay, bool clear, DeathType deathType) {

    #ifndef SAVE_MEMORY_SOUND
        setSound(SoundIndex::Dead);
    #endif

    if (clear) prince.clear();

    switch (deathType) {

        case DeathType::Falling:
            entity.pushSequence(Stance::Falling_Dead_1_Start, Stance::Falling_Dead_3_End);
            break;

        default: // case DeathType::Blade, Spikes, SwordFight
            entity.pushSequence(Stance::Falling_Dead_Blade_1_Start, Stance::Falling_Dead_Blade_2_End);
            break;
            
    }

    entity.setHealth(0);

    //if (gamePlay.isGameOver()) { // in case GameOver Gamestate is changed and end text is shown instead

    //    showSign(entity, level, SignType::GameOver);
    //
    //}
    //else {
    //
    //    showSign(entity, level, SignType::PressA);
    //
    //}
    showSign(entity, level);

}


void pushDead(Enemy &entity, bool clear) {

    #ifndef SAVE_MEMORY_SOUND
        setSound(SoundIndex::Triumph);
    #endif

    if (clear) entity.clear();
    entity.pushSequence(Stance::Falling_Dead_1_Start, Stance::Falling_Dead_3_End);
    entity.setHealth(0);
    entity.setMoveCount(64);

}


//void showSign(Prince &prince, Level &level, SignType signType) {
void showSign(Prince &prince, Level &level) {

    Sign &sign = level.getSign();
    //sign.type = signType;
    sign.counter = 20;

    switch (prince.getY()) {

        case 25:
            sign.y = 48;
            break;

        case 56:
        case 87:
            sign.y = 1;
            break;

    }

}

void playGrab() {

    #ifndef SAVE_MEMORY_SOUND
    setSound(static_cast<SoundIndex>(gamePlay.getGrab() + 1));
    #endif
    
}

#ifndef SAVE_MEMORY_ENEMY

    void isEnemyVisible(Prince &prince, bool swapEnemies, bool &isVisible, bool &sameLevelAsPrince, bool justEnteredRoom) { // Should we swap active enemies (no if stack is not empty)

        bool enemyIsVisible = false;
        bool onSameLevelAsPrince = false;

        uint8_t currentEnemy = enemy.getActiveEnemy();

        for (uint8_t i = 0; i < enemy.getEnemyCount(); i++) {

            enemy.setActiveEnemy(i);

            if (enemy.getStatus() == Status::Active || enemy.getStatus() == Status::Dormant || enemy.getStatus() == Status::Dormant_ActionReady) {

                uint8_t tileXIdx = level.coordToTileIndexX(enemy.getPosition().x);
                uint8_t tileYIdx = level.coordToTileIndexY(enemy.getPosition().y);

                if (tileXIdx >= level.getXLocation() && tileXIdx < level.getXLocation() + Constants::ScreenWidthInTiles && tileYIdx >= level.getYLocation() && tileYIdx < level.getYLocation() + Constants::ScreenHeightInTiles) {

                    enemyIsVisible = true;

                    int8_t princeTileYIdx = level.coordToTileIndexY(prince.getPosition().y);

                    if (princeTileYIdx == tileYIdx) {
                        
                        onSameLevelAsPrince = true;

                    }

                }

                if (enemy.getHealth() == 0 && enemy.getMoveCount() > 0) {

                    enemy.decMoveCount();

                }

            }

            if (enemyIsVisible) break;
            
        }


        if (!enemyIsVisible || !swapEnemies) {
            
            if (justEnteredRoom) {
                enemy.clear();
            }
            else {
                enemy.setActiveEnemy(currentEnemy);
            }

        }

        if (justEnteredRoom && enemyIsVisible) {

            BaseEntity &base = enemy.getActiveBase();
            int16_t xDelta = prince.getPosition().x - base.getPosition().x;
            
            if (base.getHealth() > 0) {

                enemy.getPosition().x = enemy.getX();
                enemy.clear();
                enemy.setStance(Stance::Upright);

                if (xDelta < 0) {

                    enemy.setX((level.getXLocation() * Constants::TileWidth) + base.getX_LeftEntry());
                    enemy.setDirection(Direction::Left);

                }
                else {

                    enemy.setX((level.getXLocation() * Constants::TileWidth) + base.getX_RightEntry());
                    enemy.setDirection(Direction::Right);

                }

            }

        }

        isVisible = enemyIsVisible;
        sameLevelAsPrince = isVisible ? onSameLevelAsPrince : false;

    }

#endif


void fixPosition() {

    switch (level.distToEdgeOfTile(prince.getDirection(), (level.getXLocation() * Constants::TileWidth) + prince.getX())) {

        case 0:
            prince.incX(2);
            break;

        case 1:
        case 5:
        case 9:
            prince.incX(1);
            break;

        case 3:
        case 7:
        case 11:
            prince.incX(-1);
            break;

        case 2:
        case 6:
        case 10:
            break;

        case 4:
        case 8:
            prince.incX(2);
            break;

    }

    prince.updateLocation(level.getXLocation(), level.getYLocation());

}


uint8_t getImageIndexFromStance(uint16_t stance) {

    FX::seekData(Constants::StanceToImageXRefFX + stance);
    uint8_t image = FX::readEnd();

    return image;
    
}


void getStance_Offsets(Direction direction, Point &offset, int16_t stance) {

    FX::seekData(Constants::Stance_XYOffsetsFX + ((stance - 1) * 2));
    offset.x = static_cast<int8_t>(FX::readPendingUInt8()) * (direction == Direction::Left ? -1 : 1) * (stance < 0 ? -1 : 1);;
    offset.y = static_cast<int8_t>(FX::readEnd()) * (stance < 0 ? -1 : 1);
        
}

void processRunningTurn() {

    if (level.canMoveForward(prince, Action::RunningTurn, prince.getDirection(), 0)) {

        prince.pushSequence(Stance::Running_Turn_1_Start, Stance::Running_Turn_13_End, Stance::Run_Repeat_8_End_Turn);

    }
    else {

        prince.pushSequence(Stance::Stopping_1_Start, Stance::Stopping_5_End, Stance::Upright);

    }

}

void saveCookie(bool enableLEDs) {

    #ifdef USE_LED
    if (enableLEDs) {
        #ifndef MICROCADE
        arduboy.setRGBled(RED_LED, 32);
        #else
        arduboy.setRGBledGreenOff();
        arduboy.setRGBledBlueOff();
        #endif
    }
    #endif

    #ifdef SAVE_TO_FX

        FX::saveGameState(cookie);

    #else

        EEPROM_Utils::saveCookie(cookie);

    #endif

    #ifdef USE_LED
    if (enableLEDs) {
        #ifndef MICROCADE
        arduboy.setRGBled(RED_LED, 0);
        arduboy.setRGBled(GREEN_LED, 32);
        #else
        arduboy.setRGBledRedOff();
        arduboy.setRGBledGreenOn();
        #endif
    }
    #endif

}


#ifndef SAVE_MEMORY_SOUND
    
    void setSound(SoundIndex index) {

        bool playSound = true;

        switch (index) {

            case SoundIndex::Override_Start ... SoundIndex::Overrride_End:
                break;

            case SoundIndex::Suppress_Start ... SoundIndex::Suppress_End:

                playSound = !sound.playing();
                break;

        }

        if (playSound) {

            switch (prince.getStance()) {

                case Stance::Falling_Dead_1_Start ... Stance::Falling_Dead_3_End:
                case Stance::Falling_Dead_Blade_1_Start ... Stance::Falling_Dead_Blade_2_End:

                    switch (index) {

                        case SoundIndex::Suppress_Start ... SoundIndex::Suppress_End:
                            playSound = false;

                        default:
                            break;

                    }

                default:
                    break;

            }

        }

        if (playSound) {
            sound.tonesFromFX(FX::readIndexedUInt24(Sounds::Table, (uint8_t)index));
        }
        
    }
    
#endif


void handleBlades() {

    uint8_t princeLX;
    uint8_t princeRX;

    int8_t tileXIdx = level.coordToTileIndexX(prince.getPosition().x);
    int8_t tileYIdx = level.coordToTileIndexY(prince.getPosition().y);

    if (prince.getDirection() == Direction::Right) {
        tileXIdx++;
    }

    ImageDetails imageDetails;
    prince.getImageDetails(imageDetails);
    
    princeLX = prince.getX() + imageDetails.reach;
    princeRX = prince.getX() + imageDetails.heel;

    if (princeLX == 0 && princeRX != 0) princeLX = princeRX;
    if (princeLX != 0 && princeRX == 0) princeRX = princeLX;

    if (princeRX < princeLX) {
        uint8_t temp = princeRX;
        princeRX = princeLX;
        princeLX = temp;
    }

    handleBlade_Single(tileXIdx, tileYIdx, princeLX, princeRX);
    handleBlade_Single(tileXIdx - 1, tileYIdx, princeLX, princeRX);

}

void handleBlade_Single(int8_t tileXIdx, int8_t tileYIdx, uint8_t princeLX, uint8_t princeRX) {

    uint8_t itemIdx = level.getItem(ItemType::Blade, tileXIdx, tileYIdx);

    if (itemIdx != Constants::NoItemFound) {

        int8_t chopperX = ((tileXIdx - level.getXLocation()) * Constants::TileWidth) + 3;
        Item &item = level.getItem(itemIdx);

        if (chopperX > princeLX &&  chopperX < princeRX && abs(item.data.blade.position) <= 5) {

            #if defined(POA_DEBUG) && defined(DEBUG_PUSH_DEAD)
            DEBUG_PRINTLN(F("pushDead 15"));
            #endif
            
            pushDead(prince, level, gamePlay, true, DeathType::Blade);

        }

    }

}
