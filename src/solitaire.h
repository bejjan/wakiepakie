// The rules of "Patiens": Klondike, one card at a time (design Update 87). No drawing and no
// clock in here, so that a computer can test it (test/solitaire_test.cpp).
//
// A card is suit * 13 + rank - 1: hearts, spades, diamonds, clubs; every other suit is red.
#pragma once

#include <stdint.h>

const int SOL_PILES = 7, SOL_SUITS = 4, SOL_DEALS = 80;
const int SOL_PILE_MAX = 19;  // six hidden, and king to ace on them
const int SOL_STOCK_MAX = 24;
const int SOL_UNDO_MAX = 200; // moves that can be taken back

// Where a card is: a pile 0 - 6, or
const int SOL_TURNED = 7;  // the turned cards, beside the stock
const int SOL_SUIT = 8;    // + suit: up there, ace to king
const int SOL_STOCK = 12;

inline int solSuit(int card) { return card / 13; }
inline int solRank(int card) { return card % 13 + 1; }

struct SolPile
{
    uint8_t count, hidden; // the first ones are face down
    uint8_t cards[SOL_PILE_MAX];
};

struct Solitaire
{
    SolPile pile[SOL_PILES];
    uint8_t stock[SOL_STOCK_MAX], turned[SOL_STOCK_MAX]; // the last one is on top
    uint8_t stockCount, turnedCount;
    uint8_t up[SOL_SUITS]; // the rank it has come to
    uint16_t moves[SOL_UNDO_MAX];
    uint8_t moveCount;
};

struct SolMove
{
    uint8_t from, card; // card: which one in the pile; those on it come along
    uint8_t to;
};

void solDeal(Solitaire &s, int deal); // one of the SOL_DEALS, which can all be won
bool solTurn(Solitaire &s);           // the next card, or the whole stock over again
// Where a card goes when it's tapped: up to its suit, or else on another pile, the next to the right
// that takes it, and an empty one last. False: nowhere (and `move` means nothing).
bool solPlace(const Solitaire &s, int from, int card, SolMove *move);
void solDo(Solitaire &s, const SolMove &move);
bool solTakeDown(Solitaire &s, int suit); // its last card, back on the first pile that takes it
bool solHint(const Solitaire &s, SolMove *move); // a move that helps; false: turn a card, or stuck
bool solStuck(const Solitaire &s);
bool solUndo(Solitaire &s);
bool solWon(const Solitaire &s);
bool solOpen(const Solitaire &s);   // every card can be seen: the rest goes by itself
bool solFinish(Solitaire &s);       // one of those; they are taken back together with the move before

const int SOL_BYTES = 480;
int solPack(const Solitaire &s, uint8_t *out); // how many bytes
bool solUnpack(Solitaire &s, const uint8_t *in, int size); // false: it isn't one, and s is as it was
