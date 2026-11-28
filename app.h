// Shared declarations for the wakiepakie sketch.
#pragma once

#include "Inkplate.h"
#include "rtttl.h"
#include "strings.h"
#include "text.h"

extern Inkplate display;

// Fonts live in fonts.cpp so each one is compiled once.
extern const GFXfont FreeSansBold24pt8b;
extern const GFXfont FreeSans18pt8b;
extern const GFXfont FreeSans12pt8b;

// ---- UI helpers (wakiepakie.ino) -------------------------------------------

// The case's frame covers the outermost pixels of the 600x600 panel, so keep
// everything at least this far from every edge. Measure it with the serial
// 'F' command (edge calibration screen).
const int16_t SAFE_MARGIN = 24;
const int16_t SAFE_MIN = SAFE_MARGIN;       // first usable pixel (x or y)
const int16_t SAFE_MAX = 600 - SAFE_MARGIN; // first pixel past the usable area
const int16_t SAFE_WIDTH = SAFE_MAX - SAFE_MIN;

// Text is UTF-8 and is converted for the Latin-1 fonts. Logs a warning on
// serial when it is wider than maxWidth, so overflowing translations show up.
void printCentered(const char *text, int16_t centerX, int16_t baselineY, int16_t maxWidth = SAFE_WIDTH);
uint16_t textWidth(const char *text); // in the current font

// Returns true once per finger-down, with the touch position in screen
// coordinates (the saved touch correction applied).
bool pollTap(uint16_t *x, uint16_t *y);
// Same, but the touch controller's own coordinates, uncorrected.
bool pollTapRaw(uint16_t *x, uint16_t *y);

// The touch controller's grid doesn't line up exactly with the display's, so
// taps are corrected per axis: screen = a * raw + b. The touch test (serial
// 'H') measures this and saves it.
void setTouchCorrection(float ax, float bx, float ay, float by);
void correctTouch(uint16_t rawX, uint16_t rawY, uint16_t *x, uint16_t *y);

// For long-running demos: true when the screen was tapped or 'x' arrived on serial.
bool demoShouldStop();

// ---- Audio (audio.cpp) -----------------------------------------------------

const uint8_t VOLUME_MIN = 1;
const uint8_t VOLUME_MAX = 5;

void audioBegin();
void audioSetVolume(uint8_t level); // VOLUME_MIN..VOLUME_MAX
uint8_t audioGetVolume();

// Play a sequence in the background. The steps must stay valid while playing.
void audioPlay(const Step *steps, int count, bool loop);
void audioStop();
bool audioBusy();

// Blocks until the sequence is done; returns false if demoShouldStop() fired.
bool audioPlayAndWait(const Step *steps, int count);

uint16_t noteHz(uint8_t midi);

// Note lists are {midi note, length in eighths}; midi 0 is a rest.
int buildMelody(Step *out, int max, const uint8_t (*notes)[2], int count, uint16_t eighthMs, uint16_t gapMs);

// ---- Demos -----------------------------------------------------------------

void runScreenDemo(); // screen_demo.cpp
void runEdgeTest();   // screen_demo.cpp
void runTouchTest();  // touch_test.cpp
void runSoundDemo();  // sound_demo.cpp
