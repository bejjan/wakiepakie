// The app page (M1) and the games it opens: "Klä på", Memory, "Patiens" and "Klossar" (design
// Update 87). Nothing in them is a race, counted against her, or makes a sound of its own.
#pragma once

#include "app.h"

void gamesLoad(); // what she was wearing, the level and the cards, from before a restart
void drawAppsPage(bool full);
void drawGame(bool full);
void appsTarget(uint8_t id);
void gameTarget(uint8_t id);
bool gameScreen(ScreenId s);  // one of the games, or its "well done!"
void gameLeft();              // another screen is coming: saves what has changed
bool gameTakes(uint8_t id);   // many quick taps: the arrows, the cards, "Ångra"
void gamesTick();             // from screensTick: what happens by itself, and shaking
