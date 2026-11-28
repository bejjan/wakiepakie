// RTTTL ringtones (the old Nokia ringtone text format) for the buzzer.
//
//   name:d=4,o=6,b=120:8c,8d,e.,p,2g#5,...
//   d = default note length (1 whole, 2 half, 4 quarter, 8, 16, 32)
//   o = default octave, b = beats (quarter notes) per minute
//   Each note: [length]note[#][.][octave][.]; "p" is a rest.
//
// No Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

#include <stdint.h>

// One step of a sound: a pitch held for a duration. hz = 0 is silence.
struct Step
{
    uint16_t hz;
    uint16_t ms;
};

// What the buzzer can play, measured with a microphone (see audio.cpp).
const uint16_t BUZZER_MIN_HZ = 627;
const uint16_t BUZZER_MAX_HZ = 2979;

struct RtttlInfo
{
    char name[32];
    int notes;           // notes and rests parsed
    int octaveShift;     // whole octaves the tune was moved to fit the buzzer
    bool fits;           // false if the tune spans more than the buzzer's range
    unsigned long totalMs;
};

// Parses an RTTTL string into steps, moved by whole octaves into the buzzer's
// range. Returns the number of steps written, or -1 if the text isn't valid
// RTTTL. info may be null.
int parseRtttl(const char *text, Step *out, int max, RtttlInfo *info);

uint16_t midiToHz(int midi);

extern const char *const BUILTIN_TUNES[];
extern const int BUILTIN_TUNE_COUNT;
