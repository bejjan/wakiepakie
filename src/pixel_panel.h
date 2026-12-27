// The pixel canvas (pixel.h) on the panel: gray refreshes, quick black-and-white updates, and
// pressed buttons.
#pragma once

#include "pixel.h"

bool pxAllocate(); // the canvas exists after this (false: no memory); pxBegin() does it too
// Start a screen: the scenery on the canvas. weather: under the sky as it is now; falling: with its
// clouds, rain or snow, too.
bool pxBegin(bool weather = false, int cond = -1 /* the sky for this WeatherCond, not the weather now */, bool falling = false);
// Start a screen in the clock face's own scenery, as it is now ("För tidigt!": the night's).
bool pxBeginScene();
// Start a screen in pure black and white: only a frame on the canvas. From one of these to another,
// and for whatever happens on them, quick updates will do. Those leave faint shadows; once much
// has changed, going to the next screen is a full refresh, which clears them (seldom in the games and
// "Gör musik").
bool pxBeginPlain();
void pxEmptyBelow(int y); // that page, from this row to its end, as when it began
// Start the page it shows as a present, asleep or just awake: Stockholm by night or day.
bool pxBeginTitle();
// Start the app page: striped wallpaper in grays, and the frame.
bool pxBeginWallpaper();
bool pxBeginGameTitle(int game, bool english); // a game's title screen, in grays (game_pages.h)
// Start a page in grays that fills the canvas itself, frame and all.
bool pxBeginOwn();
void pxCounting(); // after that: something changes every second, so no such refresh now
// Before pxShow(): the next update is less than a second away. The panel stays powered until then,
// which saves the time it takes to switch it off and on (about 0.2 s).
void pxMoreSoon();
// The next pxShow() clears this place (in cells) of what was there before: it turns black and white
// first, which leaves no shadow of the old picture. For what mustn't be seen any more.
void pxWipe(int x, int y, int w, int h);
extern int pxWipeSteps; // how many times it turns, 0-4
// The next pxShow(), if it's a quick update, grows from this place (in cells) until it fills the screen.
void pxZoom(int x, int y, int w, int h);
extern int pxZoomSteps; // how many sizes on the way, 0-6
// This draw is a quick update even though the page has grays: what changes in gray is a pattern of
// dots until the next full refresh. For something that comes up on top for a while.
void pxQuick();
// Put the canvas on the panel. The first time a screen is shown, or with full, as a full gray
// refresh (about 1 s); otherwise only the cells that changed, in black and white (about 0.35 s):
// grays among them become dot patterns until the next gray refresh.
void pxShow(bool full);

// A full gray refresh of the frame, powered up already. After a tap that goes to or from the home
// screen or the page of apps, it's a circle (ripple.cpp): it grows from the finger when something
// opens, and shrinks when that closes. Otherwise it's the library's.
void pxFullRefresh();
bool pxOnPanel(); // the panel shows a screen drawn this way
void pxLeft();    // another kind of screen has been drawn

// A tap on target id of a pixel screen, instead of the outline other screens draw.
// Does the action too (onTarget). repeats: more taps on it are likely.
void pxTap(uint8_t id, bool repeats = false);
void pxHeld(); // the button is being held, and is about to count again
// From loop(): lets go of the button when the finger is up.
void pxTick(bool fingerDown);

extern int pxShadowCells; // how much has to change for that: cells turned; 0 = never (serial "Q shadows")
