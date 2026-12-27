// The rules and the levels of "Klossar" (design Update 87): blocks that only slide along their length,
// on 6 x 6 squares. The smiling one has to go out through the door at the end of its line, on any side of
// the board. There it stops halfway: one of its squares is outside. (test/blocks_test.cpp)
#pragma once

#include <stdint.h>

const int BLOCKS_SIDE = 6, BLOCKS_MAX = 12, BLOCKS_UNDO_MAX = 250;

enum BlocksWay : uint8_t { WAY_RIGHT, WAY_DOWN, WAY_LEFT, WAY_UP }; // where the door is

struct Block
{
    int8_t x, y; // -1: halfway out
    uint8_t length;
    bool across; // or down
};

struct Blocks
{
    Block block[BLOCKS_MAX]; // the first is the smiling one
    int count;
    BlocksWay way;
    struct Slid { uint8_t block; int8_t from; } slid[BLOCKS_UNDO_MAX]; // from: its x, or its y
    int slidCount;
};

const int BLOCKS_WORLDS = 8, BLOCKS_IN_WORLD = 12, BLOCKS_LEVELS = BLOCKS_WORLDS * BLOCKS_IN_WORLD;
void blocksStart(Blocks &b, int level); // from 0
int blockAt(const Blocks &b, int x, int y); // -1: none
// The squares it can move on to, along its line: from *first to *last, except its own. The smiling one
// also has the one outside the door: BLOCKS_SIDE, or -1.
void blockReach(const Blocks &b, int block, int *first, int *last);
bool blockSlide(Blocks &b, int block, int x, int y); // to cover that square; false if it can't
bool blocksUndo(Blocks &b);
bool blocksWayOut(const Blocks &b); // nothing is between the smiling one and the door
bool blocksSolved(const Blocks &b); // it's out
void blocksOutside(const Blocks &b, int *x, int *y); // the square outside the door

int blocksFewest(int level);              // the fewest moves it can be done in
int blocksMoves(const Blocks &b);         // what she has made, without those she took back
int blocksStars(int level, int moves);    // 1 to 3; 3: it can't be done better
// stars: for each level, 0 if she hasn't solved it. The levels up to this one can be played: all until
// the last one she has solved and two more, so that one that's too hard can wait.
int blocksOpen(const uint8_t *stars);
// There were 24 levels before, and she was on this one: gives her a star for those before it. Returns
// where to go on now.
int blocksFromBefore(int next, uint8_t *stars);
