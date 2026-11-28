// Shared declarations for the wakiepakie sketch.
#pragma once

#include "Inkplate.h"

extern Inkplate display;

// Fonts live in fonts.cpp so each one is compiled once.
extern const GFXfont FreeSansBold24pt7b;
extern const GFXfont FreeSans18pt7b;
extern const GFXfont FreeSans12pt7b;

// ---- UI helpers (wakiepakie.ino) -------------------------------------------

void printCentered(const char *text, int16_t centerX, int16_t baselineY);

// Returns true once per finger-down, with the touch position.
bool pollTap(uint16_t *x, uint16_t *y);

// For long-running demos: true when the screen was tapped or 'x' arrived on serial.
bool demoShouldStop();

// ---- Audio (audio.cpp) -----------------------------------------------------

// One step of a sound: a pitch held for a duration. hz = 0 is silence.
struct Step
{
    uint16_t hz;
    uint16_t ms;
};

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

extern const uint8_t WAKE_TUNE[][2];
extern const int WAKE_TUNE_LEN;

// ---- Demos -----------------------------------------------------------------

void runScreenDemo(); // screen_demo.cpp
void runSoundDemo();  // sound_demo.cpp
