// Her own songs, made in "Gör musik" (music_screen.cpp): up to eight, each up to 16 bars long with one
// note a step. Only the list and the arithmetic, no hardware: tested by test/songs_test.cpp.
#pragma once

#include <stdint.h>

#include "rtttl.h"

const int SONGS_MAX = 8, SONG_STEPS = 128, SONG_SPEEDS = 3, SONG_LENGTHS = 3, SONG_SWINGS = 3;
const int SONG_ROWS = 15; // two octaves, F7 to F5: what the buzzer reaches, signs included
const int SONG_VIEW = 8;  // so many of them show at a time
const int SONG_VIEW_HIGH = 0, SONG_VIEW_MID = 3, SONG_VIEW_LOW = 7; // the row at the top; one octave: C7 to C6, in the middle
const int SONG_NAME_SIZE = 40;
const int SONG_ALARM_NOTES = 4; // an alarm needs at least so many, or it could be (almost) silent

enum NoteSign : uint8_t
{
    NOTE_PLAIN,
    NOTE_SHARP, // a half step up
    NOTE_FLAT,  // and down
};

// A step: 0 for a rest, otherwise 1 + the row (0 at the top) and the sign. Kept as it was placed,
// so that E flat doesn't come back as D sharp.
inline uint8_t songNote(int row, NoteSign sign) { return 1 + row + (sign << 4); }
inline int noteRow(uint8_t note) { return (note & 15) - 1; }
inline NoteSign noteSign(uint8_t note) { return (NoteSign)(note >> 4); }

struct Song
{
    uint8_t number;            // 1 - 8, its own for as long as it's there: what the alarm remembers
    char name[SONG_NAME_SIZE]; // UTF-8; empty: "Min låt" and the number
    uint8_t speed;             // 0 slow - 2 fast
    uint8_t length;            // 0 - 2: 4, 8 or 16 bars
    uint8_t swing;             // 0 none - 2 a lot: the first step of each two is the longer one
    bool waltz;                // six steps in a bar instead of eight
    bool octaves;              // two instead of one
    uint8_t steps[SONG_STEPS]; // also those that aren't heard with the settings as they are: they come back
};

extern Song songs[SONGS_MAX]; // the oldest first
extern int songCount;

int songAdd(); // an empty one; where, or -1 if the list is full
void songRemove(int i);
int songFind(int number); // where; -1: there's none

inline int songBar(const Song &s) { return s.waltz ? 6 : 8; } // steps in a bar
inline int songBars(const Song &s) { return 4 << s.length; }
inline int songRoom(const Song &s) { return songBar(s) * songBars(s); } // steps, at most SONG_STEPS
uint8_t songHeard(const Song &s, int step); // the note there; 0 if there's none, or the settings hide it

bool songEmpty(const Song &s); // no notes at all, not even hidden ones
int songNotes(const Song &s);  // those that are heard
int songLength(const Song &s); // steps up to the last note that's heard
int songLoopLength(const Song &s); // and to the end of that bar, so that it keeps time when it starts over
// A tap on a note: placed, taken away if it was there already, or given another sign. Is it there now?
bool songTap(Song &s, int step, int row, NoteSign sign);

uint16_t songNoteHz(uint8_t note); // 0 for a rest
uint16_t songStepMs(const Song &s); // on average: with swing, two steps are as long as without
uint32_t songStartMs(const Song &s, int step); // from the beginning until this step
// For the buzzer: always two for each of its steps, the note and the short silence after it.
int songPlayable(const Song &s, Step *out, int max, bool loop = false);

// For saving: a version byte, then the songs that have any notes. unpack: false if it isn't that. It
// also reads version 1: four bars, one octave, only the tempo to choose.
const int SONGS_BYTES = 2 + SONGS_MAX * (4 + SONG_NAME_SIZE + SONG_STEPS);
int songsPack(uint8_t *out); // how many bytes
bool songsUnpack(const uint8_t *in, int size);
