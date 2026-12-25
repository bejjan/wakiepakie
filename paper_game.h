// "Fritt" and "Spegel" in "Rita" (design Update 109): a paper each, to draw on with a finger. The drawing
// itself is in paper.cpp and wand.cpp, the page in rita_pages.cpp. rita_game.cpp passes on what's meant
// for this screen.
#pragma once

#include "app.h"

#include <Preferences.h>

void paperOpen(bool mirror);
void paperDraw(); // on the canvas
void paperTarget(uint8_t id);
void paperTick();
void paperEnd(); // the stroke, if she's in the middle of one
void paperLoad(Preferences &p);
bool paperChanged();
void paperSave(Preferences &p);
