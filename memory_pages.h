// The pages of Memory (design Updates 87 and 110), in pure black and white on the pixel canvas
// (pixel.h). They only draw what they're given; memory_game.cpp has the game.
#pragma once

#include "memory_rules.h"
#include "pixel.h"

// L2s: whom to play against. T_SPOT_0 + MemoryRival, or SPOT_ALONE
const uint8_t SPOT_ALONE = RIVALS;
void pageMemoryStart(const MemoryScore *scores, int record); // of both of them; record: her fewest tries, 0: none yet

const int MEMORY_FACES = 8, MEMORY_BACKS = 9; // what's on the cards, and on the back of all of them
enum MemoryCard : uint8_t
{
    CARD_DOWN,
    CARD_CHOSEN,
    CARD_FOUND, // against one of them: a pair just now, before it leaves the table
    CARD_HERS,  // it has left, and is hers
    CARD_THEIRS,
};

// L2: alone. T_SPOT_0 + card
struct MemoryPage
{
    uint8_t face[MEMORY_CARDS];
    MemoryCard card[MEMORY_CARDS];
    int found;        // pairs
    int pressed = -1; // the card under the finger
    int turning = -1; // the card seen from the side, halfway over
    uint8_t back;     // of MEMORY_BACKS
    int pair = -1;    // the face of a pair found just now
    bool cheer = false; // about that one, once both cards have been looked at
};
void pageMemory(const MemoryPage &p);
void memoryCardPlace(int card, int *x, int *y, int *w, int *h); // in cells

// L2d to L2h: against one of them. T_SPOT_0 + card
enum MemoryEvent : uint8_t // what they look like and say
{
    HER_TURN,
    HER_PAIR,
    HER_MISS,
    MY_TURN,
    THINK,
    MY_PAIR,
    MY_MISS,
    MEMORY_EVENTS,
};
struct MemoryRivalPage
{
    MemoryRival rival;
    MemoryEvent event;
    const char *text;
    uint8_t pairs[2]; // hers, theirs
    bool herTurn;
    bool taps;          // the cards can be tapped
    bool herCards;      // those that are up
    const uint8_t *face; // MEMORY_CARDS of them, as is card
    const MemoryCard *card;
    int pressed, turning; // as above
    uint8_t back;
};
void pageMemoryRival(const MemoryRivalPage &p);
void memoryRivalCardPlace(int card, int *x, int *y, int *w, int *h);

// L2i, L2j, L2k, L2m: how it went. T_SPOT_0: on, to the start. "Pappa frågar" against mom ends the same way,
// and with two players: the star and the cat.
void pageMemoryEnd(MemoryRival rival, int hers, int theirs);
void pageTwoEnd(int star, int cat);
// A box of the score, white on black if it's that one's turn. Returns the ink for the head at x + 13, 24.
uint8_t memoryScoreBox(int x, bool on, int score);
