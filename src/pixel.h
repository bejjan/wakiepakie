// The pixel redesign (design Update 52): every screen is drawn on a canvas of 200 x 200
// cells, each 3 x 3 px on the panel, in the panel's eight grays. This file is the drawing:
// plates and buttons, text in the three pixel fonts, icons, the clock digits. It follows the
// design's own scripts step by step, so a screen comes out as drawn, cell for cell.
// pixel_panel.cpp puts the canvas on the panel and handles presses.
//
// All coordinates are cells. Centres may be halves; an odd cell left over goes to the right
// or the bottom. Grays: 0 black .. 7 white.
#pragma once

#include <stdint.h>

#include "art/pixel3_icons.h"
#include "characters.h"

const int PX_N = 200;

enum PxFont : uint8_t
{
    PX_LABEL, // Jersey 10: labels, the date. Capitals 10 cells high
    PX_TITLE, // Jersey 15: titles. 15 (not on buttons: they all have the same text size)
    PX_SMALL, // Tiny5: small print, always capitals. 5
    PX_NAME,  // the design's own, for the names on the app page only. 7
};
enum PxAlign : uint8_t
{
    PX_LEFT,
    PX_CENTER,
    PX_RIGHT,
};
enum PxTone : uint8_t
{
    PX_LIGHT,
    PX_DARK,
    PX_CHOSEN, // the one of several that's on: stands out by day and at night
};

extern uint8_t *pxCanvas; // PX_N x PX_N grays
// A cell is 3 x 3 of the panel's pixels. For what's too fine for cells: one with black in only some of
// them (bit 3 * row + column), to put in the canvas.
uint8_t pxFineCell(uint16_t black);
extern bool pxNight;      // the night plates: for the clock face's buttons, the gift page, the lit tree and "Fråga pappa" only
extern bool pxPlain;      // pure black and white (Update 59): no scenery, grays, bevels or outlined titles
extern uint8_t pxPressed; // the target id under the finger, 0 = none

constexpr uint8_t pxInk() { return 0; }              // on a light plate
inline uint8_t pxLine() { return pxPlain ? pxInk() : 4; }  // dividing lines on a light plate
inline uint8_t pxFaint() { return pxPlain ? pxInk() : 3; } // text of something that's off

void pxRect(int x, int y, int w, int h, uint8_t gray);
void pxBox(int x, int y, int w, int h, uint8_t gray, int cut = 2); // with stepped corners
const int PX_ROUND = 100; // a cut of this and more: round corners, of the radius that's added
void pxBoxPart(int x, int y, int w, int h, uint8_t gray, int cut, int px, int py, int pw, int ph); // only what's inside (px, py, pw, ph)
// A frame of thick cells, with corners of its own on the inside.
void pxFrame(int x, int y, int w, int h, int cut, int thick, int insideCut, uint8_t gray);
void pxBoxTop(int x, int y, int w, int h, uint8_t gray, int cut = 2);  // only the top corners

// ---- Text (UTF-8). y is the baseline: the first row below the capitals. ----------------
// What counts is the ink: x is its left edge, its right edge or its middle.
int pxTextWidth(PxFont f, const char *s);
void pxText(PxFont f, const char *s, float x, int y, uint8_t ink, PxAlign align = PX_LEFT);
// The capitals centred on the line cy.
void pxTextMid(PxFont f, const char *s, float x, float cy, uint8_t ink, PxAlign align = PX_CENTER);
// zoom times as large, what's drawn of it centred on (cx, cy): not its capitals.
void pxTextLarge(PxFont f, const char *s, float cx, float cy, int zoom, uint8_t ink);
void pxTextSize(PxFont f, const char *s, int *w, int *h); // of what's drawn, as it is
// Straight onto the display, for the developer tools: centred on cx, in px; a cell is zoom px.
// The colour is the display's: 1 is black in 1-bit mode, 0 in 3-bit mode.
void pxPrint(PxFont f, const char *s, int cx, int y, int zoom, uint16_t color = 1);
// White, outlined in black, a cell of black below: titles and the date, on the scenery.
void pxTitle(PxFont f, const char *s, float x, int y, PxAlign align = PX_LEFT);
// Capitals for PX_SMALL (Swedish letters too). Returns out.
const char *pxUpper(const char *s, char *out, int size);
// Lines in small capitals, the first one's baseline at y; x: the middle, or the left edge.
void pxSmallLines(const char *text, float x, int y, int pitch, uint8_t ink, PxAlign align);

// Shortens text to fit in width, with ".." at the end if it had to (it can then be a letter longer).
void pxFit(PxFont f, char *text, int width);
// Widths for n keys that fill total with gaps between them, each odd or even like what's on it (ink).
void pxKeyWidths(const int *ink, int n, int total, int gap, int *width);

void pxIcon(PxIcon i, float cx, float cy, uint8_t ink); // the drawing centred, not its 16 x 16
int pxIconWidth(PxIcon i);
void pxIconTwice(PxIcon i, int cx, int cy, uint8_t ink, bool smooth = true); // twice as large, its edges smoothed

// Its top left corner; black and white: the grays its cells get.
void pxSprite(PxSprite s, int x, int y, uint8_t black = 0, uint8_t white = 7);
void pxSpriteTwice(PxSprite s, int cx, int cy, uint8_t black = 0, uint8_t white = 7); // twice as large, by its middle
// The middle of one, w wide, from its row `top` and h down.
void pxSpritePart(PxSprite s, int x, int y, int w, int h, int top);
void pxSpriteInPlace(PxSprite s, int dy = 0, uint8_t black = 0, uint8_t white = 7); // those with a place of their own
void pxSpriteAside(PxSprite s, int dx, int dy); // of its own place
int pxSpriteHeight(PxSprite s);
int pxSpriteWidth(PxSprite s);
int pxSpriteTop(PxSprite s); // of those with a place of their own
void pxWear(PxWear w, float cx, int bottom); // a piece of clothing, standing on the row above bottom
void pxName(PxName n, int x, int y); // a half of the clock's own name; its top left corner
void pxThing(PxThing t, float cx, int bottom); // the same for what's on the app page
// A settings card's head, by its head's middle (not counting motion lines) and its lowest row,
// but inside [x0, x1).
void pxCardHead(PxSprite s, float cx, int bottom, int x0, int x1);

// ---- Shapes that fit their text (pixel_shapes.cpp) --------------------------------------
// A shout: w x h, and an outline of two cells around it, whose top is at y. In the middle of the screen.
void pxBurst(int w, int h, int y, bool dark = false, int middle = PX_N / 2);
// A speech bubble with a tail from its top or bottom edge at baseX to the tip.
void pxBubble(int x, int y, int w, int h, int baseX, int tipX, int tipY);
// A smaller one, whose tail points right, or left, from its row tail and eight down.
void pxTalk(int x, int y, int w, int h, int tail, bool right = true);
void pxDotted(int x, int y, int w, int h); // the place of something that has left the table

// ---- Plates ----------------------------------------------------------------------------
struct PxFace
{
    uint8_t ink; // for what's on it
    int d;       // how far down it's pushed: add it to every y on the plate
    bool pressed;
};
// A raised plate that is a button: registers the tap target (id 0: none, it only looks like one).
// stays: the tap changes something on this screen instead of opening another, so the button is
// held down until the finger lifts.
PxFace pxButton(int x, int y, int w, int h, PxTone tone, uint8_t id, bool stays = false, bool repeats = false,
                int cut = 2);
PxFace pxPanel(int x, int y, int w, int h, PxTone tone = PX_LIGHT); // flat, not a button
PxFace pxKey(int x, int y, int w, int h, bool down, PxTone tone = PX_LIGHT, int cut = 2); // raised or pressed, not a button
float pxMid(int y, int h, int d = 0, bool flat = false);           // the middle of a plate's face
bool pxStays(uint8_t id);                                          // was it drawn with stays?

// Icon and text on one line, centred together between x0 and x1. Either may be left out.
void pxGroup(int x0, int x1, float cy, int icon, PxFont f, const char *text, uint8_t ink, int gap);
void pxTextButton(int x, int y, int w, int h, const char *text, uint8_t id, int icon, PxTone tone,
                  bool stays = false);
void pxIconButton(int x, int y, int w, int h, PxIcon icon, uint8_t id, PxTone tone, bool stays = false,
                  bool repeats = false);
// A value on a plate: right edge at xr, centred on cy. on: white on black.
void pxPill(int xr, float cy, const char *text, bool on);
// "07:00", "-4°": the clock's own digits, centred on cx, their top at y.
void pxBigDigits(const char *s, int y, int gap, float cx, int firstGap);
inline void pxBigDigits(const char *s, int y, int gap = 3, float cx = 100) { pxBigDigits(s, y, gap, cx, gap); }
// A time that's being changed: the colon stays put, so new hours don't move the minutes.
void pxBigTime(int hour, int minute, int y);

// A box from edge to edge with a row of arrows built in at the top and one at the bottom, and only
// thin lines between the parts (design Update 66). The widths and the lines between them fill 178.
struct PxColumn
{
    int width;
    float middle; // the arrows' centre line
    uint8_t up, down;
};
struct PxMiddle
{
    int y, h;
};
PxMiddle pxArrowBox(int y, int h, int arrows, const PxColumn *columns, int count);
// Setting a time in a box of its own: hours and minutes, or minutes and seconds with their names below.
// Above the middle of a number is up, below it down (T_HOUR_UP and so on); the arrows only show the way. Returns the first free row.
int pxTimeSetter(int y, int arrows, int frame, int left, int right, const char *leftName = nullptr,
                 const char *rightName = nullptr);

// A switch: right edge at xr, centred on cy. Not a button by itself.
void pxSwitch(int xr, float cy, bool on, uint8_t ink);
// For a choice where only one can be on: a ring, with a dot in it if it's this one.
void pxDot(int x, float cy, bool on, uint8_t ink);
// The smiling star, around its middle: with an outline on white, without one where it would be black on black.
void pxStarFace(float cx, float cy, uint8_t ink);
// The two of them as small as they get, for buttons, the same way: a light edge where ink is light.
void pxSmallHead(CharacterId who, float cx, float cy, uint8_t ink);
// How far something has come: fraction 0 - 1, in ink on its opposite, with an outline.
void pxBar(int x, int y, int w, int h, float fraction, uint8_t ink);
// First-time setup's steps, at the top right: at of them done.
void pxDots(int at, int count);
// The bar of three tabs at the bottom (design Update 53): alarms, stopwatch, timer.
void pxTabs(int selected);
// A tap target without a plate; stays, repeats: as for pxButton().
void pxArea(int x, int y, int w, int h, uint8_t id, bool stays, bool repeats = false);

// ---- Screens ---------------------------------------------------------------------------
void pxClear();                                                // forget what was drawn: a new screen begins
void pxHeader(const char *title, uint8_t backId, bool close = false); // back button (or an X) and title
void pxBackButton(bool close = false);                         // the button alone (T_BACK)

// Provided by pixel_panel.cpp (or a test).
uint8_t *pxRoom(); // room for another picture of PX_N x PX_N cells, to put one together in; nullptr: no memory
void pxTarget(uint8_t id, int x, int y, int w, int h, bool repeats);
