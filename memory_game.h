// Memory (design Updates 87 and 110): alone, or against one of them. How they play is in
// memory_rules.cpp, the pages in memory_pages.cpp.
#pragma once

#include "app.h"

#include <Preferences.h>

bool memoryScreen(ScreenId s);
void memoryOpen(); // from the page of apps
void drawMemory(); // on a page that has begun
void memoryTarget(uint8_t id);
void memoryTick();
bool memoryWaits(); // the other one plays: a tap now does nothing
void memoryLoad(Preferences &p);
bool memoryChanged();
void memorySave(Preferences &p);
