// The last touches, and the knocks nobody's finger explains, for finding out afterwards why a tap wasn't
// noticed: it needs no cable while it happens. Serial "Q touches" prints and clears them.
#pragma once

#include <stdint.h>

enum TouchNote : uint8_t
{
    NOTE_DOWN,    // a finger, handled
    NOTE_UP,
    NOTE_NOWHERE, // it hit no button
    NOTE_TOO_SOON, // it came while the page changed, before the new one could be seen
    NOTE_EMPTY,   // the touch screen had nothing to say
    NOTE_LINE,    // its signal had gone unnoticed; its line was still low
    NOTE_WOKE,    // it ended a nap
    NOTE_KNOCK,   // the clock moved, but no finger was felt
    NOTE_MOVED,   // somebody moved it: the light comes on, slowly
    NOTE_HAND,    // a hand by the side sensor: it comes on, softly (x, y: what it reads, and its resting level)
    NOTE_COUNT
};

void touchNote(TouchNote what, int x = -1, int y = -1); // from either core
void touchLogPrint();
