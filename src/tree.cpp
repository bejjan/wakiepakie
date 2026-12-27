#include "tree.h"

#include <math.h>
#include <string.h>

static const float BEAD_EVERY = 6, JOINS_WITHIN = 40; // cells
static const unsigned long JOINS_WITHIN_MS = 1000;
static const uint8_t VERSION = 1;

static int inside(int middle, int size, int from, int to)
{
    const int first = from + size / 2, last = to - size + size / 2;
    return middle < first ? first : middle > last ? last : middle;
}

bool treeHang(Tree &t, TreeThing thing, int x, int y, int w, int h)
{
    if (t.things == TREE_MOST_THINGS)
        return false;
    auto &n = t.thing[t.things++];
    n.thing = thing;
    n.x = inside(x, w, 0, TREE_W);
    n.y = inside(y, h, TREE_TOP, TREE_BOTTOM);
    return true;
}

static bool garlandIsLast(const Tree &t)
{
    return t.garlands && t.garland[t.garlands - 1].after == t.things;
}

bool treeUndo(Tree &t)
{
    if (garlandIsLast(t))
        t.beads -= t.garland[--t.garlands].beads;
    else if (t.things)
        t.things--;
    else
        return false;
    return true;
}

static float distance(float x0, float y0, float x1, float y1)
{
    return hypotf(x1 - x0, y1 - y0);
}

// Any of a bead's white cells, or it can't be seen.
static bool shows(int x, int y, bool (*on)(int x, int y))
{
    if (x < 0 || y < 0 || x >= TREE_W || y >= TREE_H)
        return false;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++)
            if (on(x + dx, y + dy))
                return true;
    return false;
}

static TreeDrawn passes(Tree &t, TreePen &pen, float x, float y, bool (*on)(int x, int y))
{
    if (pen.beaded && distance(pen.beadX, pen.beadY, x, y) < BEAD_EVERY)
        return TREE_SAME;
    pen.beaded = true, pen.beadX = x, pen.beadY = y; // (beside the tree, too: they stay evenly spaced)
    const int cx = lrintf(x), cy = lrintf(y);
    if (!shows(cx, cy, on))
        return TREE_SAME;
    if (t.beads == TREE_MOST_BEADS)
        return TREE_FULL;
    if (!pen.going)
        t.garland[t.garlands++] = {0, t.things};
    pen.going = true;
    t.garland[t.garlands - 1].beads++;
    t.bead[t.beads++] = {(uint8_t)cx, (uint8_t)cy};
    return TREE_MORE;
}

TreeDrawn treeDraw(Tree &t, TreePen &pen, float x, float y, unsigned long at, bool begins, bool (*on)(int x, int y))
{
    const bool joins = pen.drawing && at - pen.at <= JOINS_WITHIN_MS && distance(pen.x, pen.y, x, y) <= JOINS_WITHIN &&
                       (!pen.going || garlandIsLast(t));
    TreeDrawn drawn = TREE_SAME;
    if (!pen.drawing || (begins && !joins))
    {
        pen = {};
        pen.drawing = true;
        pen.x = x, pen.y = y;
        drawn = passes(t, pen, x, y, on);
    }
    const float fromX = pen.x, fromY = pen.y;
    const int steps = distance(fromX, fromY, x, y) * 3;
    for (int i = 1; i <= steps; i++)
    {
        const TreeDrawn now = passes(t, pen, fromX + (x - fromX) * i / steps, fromY + (y - fromY) * i / steps, on);
        if (now > drawn)
            drawn = now;
    }
    pen.x = x, pen.y = y, pen.at = at;
    return drawn;
}

int treePack(const Tree &t, uint8_t *out)
{
    uint8_t *p = out;
    *p++ = VERSION, *p++ = t.things, *p++ = t.garlands, *p++ = t.beads;
    memcpy(p, t.thing, 3 * t.things), p += 3 * t.things;
    memcpy(p, t.garland, 2 * t.garlands), p += 2 * t.garlands;
    memcpy(p, t.bead, 2 * t.beads), p += 2 * t.beads;
    return p - out;
}

static bool unpack(Tree &t, const uint8_t *p, int size)
{
    if (size < 4 || p[0] != VERSION || p[1] > TREE_MOST_THINGS || p[2] > TREE_MOST_BEADS || p[3] > TREE_MOST_BEADS ||
        size != 4 + 3 * p[1] + 2 * p[2] + 2 * p[3])
        return false;
    t.things = p[1], t.garlands = p[2], t.beads = p[3];
    p += 4;
    memcpy(t.thing, p, 3 * t.things), p += 3 * t.things;
    memcpy(t.garland, p, 2 * t.garlands), p += 2 * t.garlands;
    memcpy(t.bead, p, 2 * t.beads);
    for (int i = 0; i < t.things; i++)
        if (t.thing[i].thing >= TREE_THINGS || t.thing[i].thing == TREE_GARLAND || t.thing[i].x >= TREE_W ||
            t.thing[i].y >= TREE_BOTTOM)
            return false;
    int beads = 0, after = 0;
    for (int i = 0; i < t.garlands; i++)
    {
        const auto &g = t.garland[i];
        if (!g.beads || g.after < after || g.after > t.things)
            return false;
        beads += g.beads, after = g.after;
    }
    for (int i = 0; i < t.beads; i++)
        if (t.bead[i].x >= TREE_W || t.bead[i].y >= TREE_H)
            return false;
    return beads == t.beads;
}

bool treeUnpack(Tree &t, const uint8_t *saved, int size)
{
    t = {};
    if (unpack(t, saved, size))
        return true;
    t = {};
    return false;
}
