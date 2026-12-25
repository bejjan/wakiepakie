#pragma once

// A full gray refresh, as display.display() in 3-bit mode, but as a circle that grows from (x, y),
// in px on the screen (ripple.cpp); or, with shrinks, as one that closes in on it from the edges.
// false: it couldn't, and nothing was sent.
bool rippleRefresh(int x, int y, bool shrinks);

const int RIPPLE_MOST = 60;
extern int rippleGrow;  // how many passes later than the middle the furthest place starts, 0 - RIPPLE_MOST
extern int rippleFlash; // how many passes black takes in the clearing, and white after it, 5 - 15
