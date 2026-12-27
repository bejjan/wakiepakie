// The pages of "Rita" (design Updates 107 and 109), on the pixel canvas (pixel.h). They only draw what
// they're given; rita_game.cpp and paper_game.cpp have the rest. "Klä på", which opens from here, is in
// game_pages.cpp.
#pragma once

#include "paper.h"
#include "pixel.h"
#include "tree.h"

// ---- B1: what to do. T_SPOT_0 + one of these -----------------------------------------------------
const uint8_t SPOT_RITA_FREE = 0, SPOT_RITA_MIRROR = 1, SPOT_RITA_TREE = 2, SPOT_RITA_DRESS = 3;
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

// ---- B4 and B5: a paper, "Fritt" and "Spegel". T_SPOT_0 + one of these -------------------------------
const uint8_t SPOT_PAPER = 0, SPOT_TOOL = 1 /* + DrawTool */, SPOT_DRAW_UNDO = 5, SPOT_TRAY = 6, SPOT_ERASE_ALL = 7,
              SPOT_CABLE_OKAY = 8;
enum DrawTool : uint8_t
{
    TOOL_PEN,
    TOOL_WAND,
    TOOL_STAMP, // in "Spegel": how many copies
    TOOL_ERASER,
    DRAW_TOOLS,
};
const int WIDTHS = 3, STAMPS = 6, MIRRORS = 4;
extern const uint8_t WIDTH[WIDTHS], MIRROR[MIRRORS]; // in cells; copies
struct DrawPage
{
    const Paper *paper;
    bool mirror; // "Spegel"
    bool cable;  // the tip about it is on top
    DrawTool tool;
    uint8_t width, fill, eraser, wand, stamp, copies; // what's chosen of each: 0 is the first
};
void pageDraw(const DrawPage &p);
const int PAPER_X = 40, PAPER_Y = 10;             // where it is on the page
int trayAt(const DrawPage &p, int x);             // which of the tray's choices is at this column; -1: none
void stampOn(Paper &paper, int stamp, int x, int y); // its middle there
