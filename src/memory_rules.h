// How the other one plays Memory (design Update 110): what they remember, and how that's adjusted to
// how she's doing. The recipe is the design's tools/memory_rules.py, step by step. No Arduino
// dependencies, so it can be tested on the host (see test/).
#pragma once

#include <stdint.h>

const int MEMORY_PAIRS = 6, MEMORY_CARDS = 2 * MEMORY_PAIRS; // row by row, four in each
typedef long (*Below)(long n);                               // a random number, 0 to n - 1

enum MemoryRival : uint8_t
{
    RIVAL_DAD, // forgets, and often takes the card beside the right one
    RIVAL_MOA,
    RIVALS,
};

// They only know of cards that have been turned up, never what's on the others.
struct MemoryPlayer
{
    uint8_t room;  // how many cards they remember
    uint8_t sees;  // %: how often a card that's turned up is noticed
    uint8_t slips; // %: how often it's the one beside, when they were sure
    uint8_t count;
    uint8_t known[MEMORY_CARDS]; // the latest last
};
MemoryPlayer memoryPlayer(MemoryRival who, int room);
void memorySees(MemoryPlayer &p, int card, Below below); // it's turned up
void memoryGone(MemoryPlayer &p, int a, int b);          // a pair has left the table
// The two cards they turn, one after the other. down: a bit for each card that's face down. The first
// one is noticed (by all of watching) before the second is chosen, and then that one.
void memoryTurn(const MemoryPlayer &p, MemoryPlayer *const *watching, int watchers, const uint8_t *face, uint16_t down,
                Below below, int *first, int *second);

void memoryDeal(uint8_t *face, Below below); // MEMORY_CARDS of 0 to MEMORY_PAIRS - 1

enum MemoryResult : int8_t
{
    MEMORY_LOST = -1,
    MEMORY_DRAW,
    MEMORY_WON,
};
// Kept for each of them.
struct MemoryScore
{
    uint16_t won; // by her. What she has lost isn't counted
    uint8_t room; // how many cards they remember the next time
    uint8_t row;  // games she has won in a row, until they remember one more
};
void memoryScoreReset(MemoryScore &s, MemoryRival who);
void memoryAdjust(MemoryScore &s, MemoryRival who, MemoryResult r);
bool memorySheStarts(MemoryResult last, bool sheStarted); // when they play again

// Saved: both of them, and her fewest tries alone (0: none yet).
const int MEMORY_BYTES = 9;
void memoryPack(const MemoryScore *s, uint8_t record, uint8_t *out);
void memoryUnpack(MemoryScore *s, uint8_t *record, const uint8_t *saved, int size); // from the start if it's something else
