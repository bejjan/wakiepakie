// The tap-target registry every screen uses.
#pragma once

#include <stdint.h>

// ---- Tap targets -------------------------------------------------------------
//
// Each screen registers its tappable areas while it draws. A tap goes to the
// nearest target within TAP_SLOP px (see buttonAt in wakiepakie.ino).

struct Target
{
    int16_t x, y, w, h;
    uint8_t id;
    bool repeat; // holding it repeats the action (the set-alarm arrows)
};

void clearTargets();
void addTarget(uint8_t id, int16_t x, int16_t y, int16_t w, int16_t h, bool repeat = false);
// How far outside a target a tap still counts for it, for the scatter that
// remains after the touch correction; the closer target wins.
const int16_t TAP_SLOP = 10;
const Target *targetAt(int16_t x, int16_t y, int16_t slop);
const Target *targetList(int *count);
const int MAX_TARGETS = 64; // the Wi-Fi keyboard alone has about 40
