// The rules and the levels of "Klossar" (design Update 87): blocks that only slide along their length,
// on 6 x 6 squares. The smiling one has to get out to the right. (test/blocks_test.cpp)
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

int blocksLevels();
void blocksStart(Blocks &b, int level); // from 0
int blockAt(const Blocks &b, int x, int y); // -1: none
// The squares it can move on to, along its line: from *first to *last, except its own.
void blockReach(const Blocks &b, int block, int *first, int *last);
bool blockSlide(Blocks &b, int block, int x, int y); // to cover that square; false if it can't
bool blocksUndo(Blocks &b);
bool blocksSolved(const Blocks &b);
