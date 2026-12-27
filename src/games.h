// The app page (M1) and the games it opens (design Updates 87 and 94 to 96). "Matte" has files of its
// own, maths_game.cpp and on. Only that one is a race, and nothing in any of them counts against her.
#pragma once

#include "app.h"

void gamesLoad(); // what she was wearing, the level and the cards, from before a restart
void drawAppsPage(bool full);
void drawGamesPage(bool full); // the box of games on the shelf
void drawGame(bool full);
void appsTarget(uint8_t id);
void gamesTarget(uint8_t id);
void gameTarget(uint8_t id);
bool gameScreen(ScreenId s);  // one of the games, or its "well done!"
void gameLeft();              // another screen is coming: saves what has changed
bool gameTakes(uint8_t id);   // many quick taps: the arrows, the cards, "Ångra"
void gamesTick();             // from screensTick: what happens by itself, and shaking
