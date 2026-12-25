// Reads the touch screen on the other core for as long as this exists: the panel keeps the main loop
// busy for a quarter of a second or more, and quick taps in that time would otherwise be lost.
// handleTouch() gets them afterwards, in order, unless another screen has come up by then.
// drawScreen() has one, so it takes one more only where something else keeps the loop busy, or to have
// several updates in one go. (wakiepakie.ino; does nothing in the simulator.)
#pragma once

#include <stdint.h>

struct CaughtTap
{
    uint16_t x, y; // as the touch screen gave them
    bool clicked;  // the sound has been played
    unsigned long at;
};

struct TouchCatch
{
    // A tap on a button for quick pressing (arrows, the keyboard's keys) clicks at once.
    TouchCatch();
    ~TouchCatch();
};
void dropCaughtTaps(); // what they were meant for is gone
bool tapsWaiting();    // there is one for this screen

// Where the finger goes, for drawing: also while the panel is busy. In px, corrected.
struct TrailPoint
{
    uint16_t x, y;
    unsigned long at;
    bool begins; // it has just touched the screen
};
void trailWatch(bool on);                // keep it from now on, or stop
int trailTake(TrailPoint *out, int most); // what's new, oldest first
