// "Fråga pappa" (design Updates 94 and 97): she shakes the clock until the crystal ball is full, and dad
// answers. games.cpp passes on what's meant for this screen.
#pragma once

#include "app.h"

#include <Preferences.h>

void askOpen();           // to where a question is asked
void drawAsk();
void askTarget(uint8_t id);
void askTick();
void askLeft();           // another screen is coming, or the alarm: no more sounds from here
void askLoad(Preferences &p); // which answers have been given: none comes back until all have
bool askChanged();
void askSave(Preferences &p);
bool askBusy();           // she's shaking, or he's thinking: a finger that slipped doesn't matter
