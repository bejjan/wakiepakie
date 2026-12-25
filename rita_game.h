// "Rita" (design Update 107): its start, and the Christmas tree she decorates. "Klä på" opens from here,
// but is in games.cpp, which passes on what's meant for these screens. The tree itself is in tree.cpp and
// the pages in rita_pages.cpp.
#pragma once

#include "app.h"

#include <Preferences.h>

bool ritaScreen(ScreenId s);
void ritaOpen(); // from the page of apps
void drawRita(bool full);
void ritaTarget(uint8_t id);
void ritaTick();
bool ritaTakes(int spot); // tapped many times in a row
void ritaLoad(Preferences &p);
bool ritaChanged();
void ritaSave(Preferences &p);
