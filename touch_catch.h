// Reads the touch screen on the other core for as long as this exists, for redraws that come by
// themselves: a quick tap that begins and ends while the panel is busy would otherwise be lost.
// The next handleTouch() gets it. (wakiepakie.ino; does nothing in the simulator.)
#pragma once

struct TouchCatch
{
    TouchCatch();
    ~TouchCatch();
};
