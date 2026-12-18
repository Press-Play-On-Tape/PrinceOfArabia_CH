#pragma once

// The functions of the sketch's tabs (the Arduino IDE declares these itself;
// scripts/build.sh joins the tabs and needs them declared first).

void loadCookie();
void loadCookie();
void game_Init();
void game_StartLevel();
uint16_t getMenuData(uint24_t table);
void game();
void moveBackwardsWithSword(Prince & prince);
void moveBackwardsWithSword(BaseEntity entity, BaseStack stack);
void render(bool sameLevelAsPrince);
void renderHUD(bool sameLevelAsPrince);
void renderMenu();
void renderNumber(uint8_t x, uint8_t y, uint8_t number);
void renderNumber_Small(uint8_t x, uint8_t y, uint8_t number);
void renderNumber_Upright(uint8_t x, uint8_t y, uint8_t number);
void renderTorches(uint8_t x1, uint8_t x2, uint8_t y);
void splashScreen_Init();
void splashScreen();
void setTitleFrame(TitleFrameIndex index);
void title_Init();
void saveSoundState();
void title();
bool testScroll(GamePlay &gamePlay, Prince &prince, Level &level);
void pushSequence();
void processJump(uint24_t pos);
void processRunJump(Prince &prince, Level &level, bool testEnemy);
void processStandingJump(Prince &prince, Level &level);
void initFlash(Prince &prince, Level &level, FlashType flashType);
void initFlash(Enemy &enemy, Level &level, FlashType flashType);
uint8_t activateSpikes(Prince &prince, Level &level);
void activateSpikes_Helper(Item &spikes);
void pushJumpUp_Drop(Prince &prince);
bool leaveLevel(Prince &prince, Level &level);
void pushDead(Prince &entity, Level &level, GamePlay &gamePlay, bool clear, DeathType deathType);
void pushDead(Enemy &entity, bool clear);
void showSign(Prince &prince, Level &level);
void playGrab();
void fixPosition();
uint8_t getImageIndexFromStance(uint16_t stance);
void getStance_Offsets(Direction direction, Point &offset, int16_t stance);
void processRunningTurn();
void saveCookie(bool enableLEDs);
void handleBlades();
void handleBlade_Single(int8_t tileXIdx, int8_t tileYIdx, uint8_t princeLX, uint8_t princeRX);

#ifndef SAVE_MEMORY_ENEMY
void isEnemyVisible(Prince &prince, bool swapEnemies, bool &isVisible, bool &sameLevelAsPrince, bool justEnteredRoom);
#endif

#ifndef SAVE_MEMORY_SOUND
void setSound(SoundIndex index);
#endif
