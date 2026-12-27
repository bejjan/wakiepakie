// The rules and the levels of "Klossar" (design Update 87): blocks that only slide along their length,
// on 6 x 6 squares. The smiling one has to go out through the door to the right of its row (Update 96),
// where it stops halfway, at x 5. (test/blocks_test.cpp)
#pragma once

#include <stdint.h>

const int BLOCKS_SIDE = 6, BLOCKS_MAX = 12, BLOCKS_UNDO_MAX = 250;

struct Block
{
    uint8_t x, y, length;
    bool across; // or down
};

struct Blocks
{
    Block block[BLOCKS_MAX]; // the first is the smiling one
    int count;
    struct Slid { uint8_t block, from; } slid[BLOCKS_UNDO_MAX]; // from: its x, or its y
    int slidCount;
};

const int BLOCKS_WORLDS = 8, BLOCKS_IN_WORLD = 12, BLOCKS_LEVELS = BLOCKS_WORLDS * BLOCKS_IN_WORLD;
void blocksStart(Blocks &b, int level); // from 0
int blockAt(const Blocks &b, int x, int y); // -1: none
// The squares it can move on to, along its line: from *first to *last, except its own. The smiling one
// also has the one outside the door: BLOCKS_SIDE.
void blockReach(const Blocks &b, int block, int *first, int *last);
bool blockSlide(Blocks &b, int block, int x, int y); // to cover that square; false if it can't
bool blocksUndo(Blocks &b);
bool blocksWayOut(const Blocks &b); // nothing is between the smiling one and the door
bool blocksSolved(const Blocks &b); // it's out

int blocksFewest(int level);              // the fewest moves it can be done in
int blocksMoves(const Blocks &b);         // what she has made, without those she took back
int blocksStars(int level, int moves);    // 1 to 3; 3: it can't be done better
// stars: for each level, 0 if she hasn't solved it. The levels up to this one can be played: all until
// the last one she has solved and two more, so that one that's too hard can wait.
int blocksOpen(const uint8_t *stars);
// There were 24 levels before, and she was on this one: gives her a star for those before it. Returns
// where to go on now.
int blocksFromBefore(int next, uint8_t *stars);
