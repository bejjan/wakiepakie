// Reads the touch screen on the other core for as long as this exists: the panel keeps the main loop
// busy for a quarter of a second or more, and quick taps in that time would otherwise be lost.
// handleTouch() gets them afterwards, in order, unless another screen has come up by then.
// (wakiepakie.ino; does nothing in the simulator.)
#pragma once

#include <stdint.h>

struct CaughtTap
{
    uint16_t x, y; // as the touch screen gave them
    bool clicked;  // the sound has been played
};

struct Target;

struct TouchCatch
{
    // again: the button just pressed. A new tap on it clicks at once.
    TouchCatch(const Target *again = nullptr);
    ~TouchCatch();
};
