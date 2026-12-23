// The app page and the games in it, in pure black and white (design Update 87), on the pixel canvas
// (pixel.h). They only draw what they're given; games.cpp has the games.
//
// Where a tap goes is T_SPOT_0 and up, with a meaning of its own on each page, below.
#pragma once

#include "blocks.h"
#include "pixel.h"
#include "solitaire.h"
#include "weather.h"

// ---- M1: the apps. T_SPOT_0 + App ----------------------------------------------------------------
enum App : uint8_t
{
    APP_ALARM,
    APP_TIMER,
    APP_WEATHER,
    APP_MUSIC,
    APP_DRESS,
    APP_MEMORY,
    APP_SOLITAIRE,
    APP_BLOCKS,
    APP_SETTINGS,
    APP_COUNT,
};
void pageApps(WeatherCond weather);

// ---- L1: "Klä på" --------------------------------------------------------------------------------
enum Slot : uint8_t
{
    SLOT_HAT,
    SLOT_EXTRA,
    SLOT_TOP,
    SLOT_LEGS,
    SLOT_SHOES,
    SLOT_COUNT,
};
// What can be worn there; 0 is nothing.
enum : uint8_t { WORN_MOSSA = 1, WORN_KEPS, WORN_KRONA, WORN_PARTY, WORN_TOMTE };
enum : uint8_t { WORN_HALSDUK = 1, WORN_VANTAR, WORN_SOLGLASOGON };
enum : uint8_t { WORN_T_SHIRT = 1, WORN_TROJA, WORN_JACKA, WORN_REGNJACKA, WORN_OVERALL };
enum : uint8_t { WORN_BYXOR = 1, WORN_SHORTS, WORN_KJOL };
enum : uint8_t { WORN_GYMPASKOR = 1, WORN_KANGOR, WORN_STOVLAR };
const uint8_t SLOT_CHOICES[SLOT_COUNT] = {6, 4, 6, 4, 4}; // with nothing

enum DressFace : uint8_t
{
    FACE_HAPPY,
    FACE_LAUGH,
    FACE_EXCITED,
};
struct DressPage
{
    uint8_t character;
    DressFace face;
    uint8_t worn[SLOT_COUNT];
};
const uint8_t SPOT_DRESS_NEXT = 5, SPOT_DRESS_DICE = 10, SPOT_DRESS_FACE = 11; // 0 - 4: one back in that slot
void pageDress(const DressPage &p);

// ---- L2: Memory. T_SPOT_0 + card -----------------------------------------------------------------
const int MEMORY_FACES = 8, MEMORY_PAIRS = 6, MEMORY_CARDS = 2 * MEMORY_PAIRS;
enum MemoryCard : uint8_t
{
    CARD_DOWN,
    CARD_CHOSEN,
    CARD_FOUND,
};
struct MemoryPage
{
    uint8_t face[MEMORY_CARDS];
    MemoryCard card[MEMORY_CARDS];
    int found;        // pairs
    int pressed = -1; // the card under the finger
    int turning = -1; // the card seen from the side, halfway over
    int pair = -1;    // the face of a pair found just now
    bool cheer = false; // about that one, once both cards have been looked at
};
void pageMemory(const MemoryPage &p);
void memoryCardPlace(int card, int *x, int *y, int *w, int *h); // in cells

// ---- L3: "Patiens" -------------------------------------------------------------------------------
enum SolitaireAsk : uint8_t
{
    ASK_NOTHING,
    ASK_NEW,   // a new game?
    ASK_STUCK, // the same, as no moves are left
};
struct SolitairePage
{
    const Solitaire *game;
    const SolMove *tip; // framed: the card and the place
    bool tipStock;      // framed: the stock
    SolitaireAsk ask;
    int pressed;     // under the finger, or where that card went: as solitaireAt() says it; -1 for nothing
    int pressedCard; // in a pile: this one and those on it
    bool halfway;    // those are halfway here from (x, y)
    int x, y;
};
void solitairePlace(const Solitaire &s, int at, int card, int *x, int *y); // where it is, in cells
const uint8_t SPOT_TABLE = 0, SPOT_UNDO = 1, SPOT_TIP = 2, SPOT_NEW = 3, SPOT_NO = 4, SPOT_YES = 5;
void pageSolitaire(const SolitairePage &p);
// Which card is at a cell on the table: a pile, SOL_TURNED, SOL_STOCK or SOL_SUIT + suit; -1: nothing.
// strip: how much of the open cards under others shows, 0 if there are none.
int solitaireAt(const Solitaire &s, int x, int y, int *card, int *strip);

// ---- L4: "Klossar" -------------------------------------------------------------------------------
const uint8_t SPOT_BOARD = 0, SPOT_BLOCK_UNDO = 1, SPOT_AGAIN = 2;
// level from 1; the blocks: -1 for none. shift: how far (in cells) the pressed one is from its place.
void pageBlocks(const Blocks &b, int level, int chosen, int pressed, int shift = 0);
const int BLOCK_SQUARE = 25; // in cells
void blocksCell(int x, int y, int *column, int *row);    // the square at (or nearest to) a cell

// ---- L2c, L3c, L4c: well done! T_SPOT_0 --------------------------------------------------------------
void pageWon(PxSprite head, const char *shout, const char *small, const char *button);
