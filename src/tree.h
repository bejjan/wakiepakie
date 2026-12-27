// The Christmas tree in "Rita" (design Update 107): what hangs in it, in the order it was hung, and the
// garlands, which follow the finger. Places are in the tree picture's own cells. No Arduino dependencies,
// so it can be tested on the host (see test/).
#pragma once

#include <stdint.h>

// In the order they lie in the box. They're saved, so they keep their numbers.
enum TreeThing : uint8_t
{
    TREE_BALL,
    TREE_STRIPED,
    TREE_CANDLE,
    TREE_STAR,
    TREE_GARLAND, // not a thing that hangs: beads
    TREE_CANE,
    TREE_GINGERBREAD,
    TREE_PRESENT,
    TREE_DAD,
    TREE_MOA,
    TREE_THINGS,
};
const int TREE_W = 122, TREE_H = 148;           // the picture
const int TREE_TOP = -7, TREE_BOTTOM = 149;     // rows where things can be: above it and below it, too
const int TREE_MOST_THINGS = 40, TREE_MOST_BEADS = 160;

struct Tree
{
    uint8_t things, garlands, beads;
    struct
    {
        uint8_t thing, x, y; // its middle
    } thing[TREE_MOST_THINGS];
    struct
    {
        uint8_t beads, after; // after how many things it was drawn
    } garland[TREE_MOST_BEADS];
    struct
    {
        uint8_t x, y;
    } bead[TREE_MOST_BEADS]; // of all garlands, the first one's first
};
inline bool treeEmpty(const Tree &t) { return !t.things && !t.garlands; }

// w x h: its picture, all of which stays inside. false: there's no room for more.
bool treeHang(Tree &t, TreeThing thing, int x, int y, int w, int h);
bool treeUndo(Tree &t); // the last thing, or the whole of the last garland

// The finger that draws a garland.
struct TreePen
{
    bool drawing, beaded;
    bool going; // its garland is the last one in the tree
    float x, y, beadX, beadY;
    unsigned long at;
};
enum TreeDrawn : uint8_t
{
    TREE_SAME,
    TREE_MORE, // beads
    TREE_FULL, // no room for the next one
};
// The finger is at (x, y). It gets a bead every sixth cell of the way there. begins: it has just touched
// the screen; that goes on with the same garland if it's soon and near enough. on: is this cell the tree's?
TreeDrawn treeDraw(Tree &t, TreePen &pen, float x, float y, unsigned long at, bool begins, bool (*on)(int x, int y));

const int TREE_BYTES = 4 + 3 * TREE_MOST_THINGS + 4 * TREE_MOST_BEADS; // at most
int treePack(const Tree &t, uint8_t *out);               // returns how many
bool treeUnpack(Tree &t, const uint8_t *saved, int size); // false: that's no tree, and t is empty
