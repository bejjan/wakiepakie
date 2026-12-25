// The pages of "Rita" (design Update 107), on the pixel canvas (pixel.h). They only draw what they're
// given; rita_game.cpp has the rest. "Klä på", which opens from here, is in game_pages.cpp.
#pragma once

#include "pixel.h"
#include "tree.h"

// ---- B1: what to do. T_SPOT_0 + one of these -----------------------------------------------------
const uint8_t SPOT_RITA_TREE = 0, SPOT_RITA_DRESS = 1;
void pageRita();

// ---- B2: the tree. T_SPOT_0 + one of these -------------------------------------------------------
const uint8_t SPOT_TREE = 0, SPOT_TREE_BOX = 1, SPOT_TREE_UNDO = 2, SPOT_TREE_BARE = 3, SPOT_TREE_LIGHT = 4;
struct TreePage
{
    const Tree *tree;
    TreeThing chosen;
    bool drag; // the tip about garlands: she hasn't drawn one yet
};
void pageTree(const TreePage &p);
const int TREE_X = 69, TREE_Y = 11;    // where its picture is on the page
TreeThing treeBoxAt(int x, int y);     // the compartment at (or nearest to) a cell
bool treeCell(int x, int y);           // is there tree at this cell of its picture? (after pageTree())
void treeThingSize(TreeThing t, int *w, int *h); // as it hangs, with its light edge

// ---- B3: the tree with its lights on, in grays. The whole canvas is its own ------------------------
// candles: 0 or 1, which way the flames lean. sameRoom: only that has changed since the last time.
void pageTreeLit(const Tree &t, int candles, bool sameRoom);
