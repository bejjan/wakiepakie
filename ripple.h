#pragma once

// A full gray refresh, as display.display() in 3-bit mode, but as a circle that grows from (x, y),
// in px on the screen (ripple.cpp); or, with shrinks, as one that closes in on it from the edges.
// false: it couldn't, and nothing was sent.
bool rippleRefresh(int x, int y, bool shrinks);

// In how many of a gray refresh's 8 passes black is driven black: 5 in the library, more is blacker. A quick
// update does it 9 times, for a shorter while each: with 5 here, black turns paler at every full refresh.
void panelBlack(int passes);
const int BLACK_LIBRARY = 5, BLACK_MOST = 8;
extern int fullBlack; // what every full refresh uses

const int RIPPLE_MOST = 60;
extern int rippleGrow;  // how many passes later than the middle the furthest place starts, 0 - RIPPLE_MOST
extern int rippleRow;   // how long a row with grays in it is driven, at least, in tenths of a microsecond
void rippleTimes();     // measures ("Q ripple 25 15 250")
extern int rippleFlash; // how many passes black takes in the clearing, and white after it, 5 - 15
