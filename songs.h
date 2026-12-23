// Her own songs, made in "Gör musik" (music_screen.cpp): up to eight, each 32 steps long with one
// note a step. Only the list and the arithmetic, no hardware: tested by test/songs_test.cpp.
#pragma once

#include <stdint.h>

#include "rtttl.h"

const int SONGS_MAX = 8, SONG_STEPS = 32, SONG_PART = 8, SONG_ROWS = 8, SONG_SPEEDS = 3;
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
    uint8_t steps[SONG_STEPS];
};

extern Song songs[SONGS_MAX]; // the oldest first
extern int songCount;

int songAdd(); // an empty one; where, or -1 if the list is full
void songRemove(int i);
int songFind(int number); // where; -1: there's none
int songNotes(const Song &s);
int songLength(const Song &s); // steps up to the last note
int songLoopLength(const Song &s); // and to the end of that part, so that it keeps time when it starts over
// A tap on a note: placed, taken away if it was there already, or given another sign. Is it there now?
bool songTap(Song &s, int step, int row, NoteSign sign);

uint16_t songNoteHz(uint8_t note); // 0 for a rest
uint16_t songStepMs(const Song &s);
// For the buzzer: always two for each of its steps, the note and the short silence after it.
int songPlayable(const Song &s, Step *out, int max, bool loop = false);

// For saving: a version byte, then the songs that have any notes. unpack: false if it isn't that.
const int SONGS_BYTES = 2 + SONGS_MAX * (2 + SONG_NAME_SIZE + SONG_STEPS);
int songsPack(uint8_t *out); // how many bytes
bool songsUnpack(const uint8_t *in, int size);
