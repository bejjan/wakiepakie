// The design's shared visual language (Figma "wakiepakie UI"), drawn with GFX
// primitives, plus the tap-target registry every screen uses.
#pragma once

#include <stdint.h>

#include <Inkplate.h> // GFXfont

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
const Target *targetAt(int16_t x, int16_t y, int16_t slop);
const Target *targetList(int *count);
const int MAX_TARGETS = 64; // the Wi-Fi keyboard alone has about 40
// Outline drawn around a target while it's pressed.
void drawPressed(const Target &t, uint16_t color);

// ---- Text ---------------------------------------------------------------------

// Left-aligned / centred UTF-8 text in the current font. '\n' starts a new line.
void textLines(const char *text, int16_t x, int16_t baseline, int16_t lineHeight, bool centered);
// Left-aligned text word-wrapped to maxWidth; returns the number of lines drawn.
int textWrapped(const char *text, int16_t x, int16_t baseline, int16_t maxWidth, int16_t lineHeight,
                int maxLines = 4);
// Titles: white letters with a black outline and a drop shadow (FreeSansBold24).
// font: the title font (PixelTitle) unless given.
void outlinedText(const char *text, int16_t x, int16_t baseline, bool centered = false, const GFXfont *font = nullptr);

// ---- Shapes -------------------------------------------------------------------

void fillThickLine(float x0, float y0, float x1, float y1, float w, uint16_t color);
// Diagonal stripes every 26 px, bottom-left to top-right (backgrounds).
void drawStripes(int16_t x, int16_t y, int16_t w, int16_t h, int16_t spacing, int16_t width, uint16_t color);
// White rounded panel with a black border and an offset black drop shadow.
// selected: thicker border and a check badge at the top-right.
void drawPanel(int16_t x, int16_t y, int16_t w, int16_t h, bool selected = false, int16_t shadow = 8,
               uint16_t fill = 0 /* WHITE */);
void drawCheckBadge(int16_t cx, int16_t cy);
// Pill: rounded label, black with white text (or outlined when !filled).
void drawPill(int16_t x, int16_t y, int16_t w, int16_t h, const char *text, bool filled = true);
// Speech box: white rounded box with a border; optional tail towards (tx, ty).
void drawSpeechBox(int16_t x, int16_t y, int16_t w, int16_t h, int16_t border, int16_t tailX = -1,
                   int16_t tailY = -1);
// Jagged "burst" text plate: 28 points alternating radius 1.0 / 0.8.
void drawBurst(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t fill, uint16_t stroke);
void drawDashedCircle(int16_t cx, int16_t cy, int16_t r, int16_t thickness, uint16_t color);
void drawDashedRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color);
// close: an X instead of the back chevron (the settings menu closes, Update 27).
void drawBackButton(int16_t x = 20, int16_t y = 16, bool close = false);

// ---- Icons (centred on cx, cy; size is roughly the icon's width) --------------

void iconGear(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconMenu(int16_t cx, int16_t cy, int16_t size, uint16_t color);  // hamburger: the clock's settings button
void iconReset(int16_t cx, int16_t cy, int16_t size, uint16_t color); // counter-clockwise arrow
void iconPin(int16_t cx, int16_t cy, int16_t size, uint16_t color);   // map pin: Plats
void iconClose(int16_t cx, int16_t cy, int16_t size, uint16_t color); // X: closes the settings menu
void iconForward(int16_t cx, int16_t cy, int16_t size, uint16_t color); // right chevron: System rows
void iconFace(int16_t cx, int16_t cy, int16_t size, uint16_t color);  // a face: Vem väcker?
void iconBolt(int16_t cx, int16_t cy, int16_t size, uint16_t color);  // lightning: Hur vild?
void iconPalette(int16_t cx, int16_t cy, int16_t size, uint16_t color); // paint palette: Utseende
void iconBug(int16_t cx, int16_t cy, int16_t size, uint16_t color);   // developer mode
void iconBellOff(int16_t cx, int16_t cy, int16_t size, uint16_t color); // the alarm-off pill
void iconBell(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconShake(int16_t cx, int16_t cy, int16_t size, uint16_t color); // shake to snooze
void iconHand(int16_t cx, int16_t cy, int16_t size, uint16_t color);  // wave for light
void iconNote(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconSpeaker(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconSparkle(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconClock(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconGlobe(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconSun(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconMoon(int16_t cx, int16_t cy, int16_t size, uint16_t color, uint16_t background);
void iconCheck(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconChevron(int16_t cx, int16_t cy, int16_t size, bool up, uint16_t color);
void iconZzz(int16_t x, int16_t y, int16_t size, uint16_t color);
void iconWifi(int16_t cx, int16_t cy, int16_t size, uint16_t color, bool crossed = false);
void iconPhone(int16_t cx, int16_t cy, int16_t size, uint16_t color);
void iconDownload(int16_t cx, int16_t cy, int16_t size, uint16_t color);
// Half sun on a horizon with an arrow: up for sunrise, down for sunset.
void iconSunEvent(int16_t cx, int16_t cy, int16_t size, bool rise, uint16_t color);
