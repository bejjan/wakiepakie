// "Matte" (design Update 95): she plays sums against the clock, or against dad and Moa. The rules are
// in maths.cpp and the pages in maths_pages.cpp. games.cpp passes on what's meant for these screens.
#pragma once

#include "app.h"

#include <Preferences.h>

bool mathsScreen(ScreenId s);
void mathsOpen(); // from the page of apps: the start, or the round that was interrupted
void mathsOpenLevels();
int mathsLevel(); // the one she's at
void drawMaths(bool full);
void mathsTarget(uint8_t id);
void mathsTick();
bool mathsWaits(); // an answer is being shown: a tap now is only too early
void mathsLoad(Preferences &p);
bool mathsChanged();
void mathsSave(Preferences &p);
