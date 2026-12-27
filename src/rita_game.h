// "Rita" (design Updates 107 and 109): its start, and the Christmas tree she decorates. "Fritt" and
// "Spegel" are in paper_game.cpp. "Klä på" opens from here, but is in games.cpp, which passes on what's
// meant for these screens. The tree itself is in tree.cpp and the pages in rita_pages.cpp.
#pragma once

#include "app.h"

#include <Preferences.h>

bool ritaScreen(ScreenId s);
void ritaOpen(); // from the page of apps
void drawRita(bool full);
void ritaTarget(uint8_t id);
void ritaTick();
void ritaLeft(); // before it's saved
bool ritaTakes(int spot); // tapped many times in a row
void ritaLoad(Preferences &p);
bool ritaChanged();
void ritaSave(Preferences &p);
