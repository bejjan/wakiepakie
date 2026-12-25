// The app page and the games in it, in pure black and white (design Update 87), on the pixel canvas
// (pixel.h). They only draw what they're given; games.cpp has the games.
//
// Where a tap goes is T_SPOT_0 and up, with a meaning of its own on each page, below.
#pragma once

#include "ask.h"
#include "blocks.h"
#include "outfit.h"
#include "pixel.h"
#include "solitaire.h"
#include "weather.h"

// ---- M1: the apps. T_SPOT_0 + App ----------------------------------------------------------------
enum App : uint8_t
{
    APP_MATHS,
    APP_ASK,
    APP_WEATHER,
    APP_MUSIC,
    APP_RITA,
    APP_MEMORY,
    APP_SOLITAIRE,
    APP_BLOCKS,
    APP_SETTINGS,
    APP_COUNT,
};
void pageApps(WeatherCond weather);

// ---- L1: "Klä på" --------------------------------------------------------------------------------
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
    Outfit outfit;
};
// The wardrobe's compartments, from the top left; the dice is in the last one. They're one target, so
// wardrobeAt() tells which one a tap was in, from its cell.
struct Garment
{
    Slot slot;
    uint8_t worn;
};
const int GARMENTS_THERE = 19;
extern const Garment WARDROBE[GARMENTS_THERE];
int wardrobeAt(int x, int y); // GARMENTS_THERE: the dice
const uint8_t SPOT_WARDROBE = 0, SPOT_DRESS_DICE = 1, SPOT_DRESS_FACE = 2; // .. + character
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
// A box with a question or a tip on top of a page; its buttons go below, at 22-178, 108-136.
void pagePopup(const char *title, const char *line);
// Which card is at a cell on the table: a pile, SOL_TURNED, SOL_STOCK or SOL_SUIT + suit; -1: nothing.
// strip: how much of the open cards under others shows, 0 if there are none.
int solitaireAt(const Solitaire &s, int x, int y, int *card, int *strip);

// ---- L4: "Klossar" -------------------------------------------------------------------------------
const uint8_t SPOT_BOARD = 0, SPOT_BLOCK_UNDO = 1, SPOT_AGAIN = 2, SPOT_OUT = 3, SPOT_HELP_OK = 4;
// level from 1; the blocks: -1 for none. shift: how far (in cells) the pressed one is from its place.
// help: what it's all about, on top, the first time.
void pageBlocks(const Blocks &b, int level, int chosen, int pressed, int shift = 0, bool help = false);
const int BLOCK_SQUARE = 25; // in cells
void blocksCell(int x, int y, int *column, int *row);    // the square at (or nearest to) a cell

// ---- L5: "Fråga pappa". T_SPOT_0: the crystal ball, with an answer in it ------------------------
const int ASK_WAITING = -1, ASK_THINKING = -2, ASK_TURNS = 3; // instead of an answer; the pictures of its swirl
void pageAsk(int answer, int turn);
void pageAskShaking(int step, int side, int turn); // step: 1 to 6, how full the ball is; side: -1 or 1, the head's

// ---- L2c, L3c, L4c: well done! T_SPOT_0 --------------------------------------------------------------
void pageWon(PxSprite head, const char *shout, const char *small, const char *button, int stars = 0); // stars: of three; 0: none here
