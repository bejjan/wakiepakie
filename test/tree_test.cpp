// Host tests for tree.cpp: hanging things in the Christmas tree, garlands that follow the finger, undo,
// and what's saved.
//   c++ -std=c++17 -iquote src test/tree_test.cpp src/tree.cpp -o build/tree_test && build/tree_test
#include "tree.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static bool everywhere(int, int) { return true; }
static bool leftHalf(int x, int y) { return x >= 0 && x < 60 && y >= 0 && y < TREE_H; }

static bool same(const Tree &a, const Tree &b)
{
    uint8_t x[TREE_BYTES], y[TREE_BYTES];
    const int n = treePack(a, x);
    return n == treePack(b, y) && !memcmp(x, y, n);
}

int main()
{
    // Things stay inside, all of them: 122 columns, from 7 rows above the picture to 1 below it.
    Tree t = {};
    assert(treeEmpty(t) && !treeUndo(t));
    assert(treeHang(t, TREE_BALL, 60, 70, 17, 20) && t.thing[0].x == 60 && t.thing[0].y == 70);
    treeHang(t, TREE_STAR, -5, -20, 21, 21);
    assert(t.thing[1].x == 10 && t.thing[1].y == 3);
    treeHang(t, TREE_PRESENT, 200, 200, 19, 19);
    assert(t.thing[2].x == TREE_W - 10 && t.thing[2].y == TREE_BOTTOM - 10);
    treeHang(t, TREE_CANE, 200, 200, 16, 21); // an even width: its middle is right of the middle
    assert(t.thing[3].x == TREE_W - 8);
    assert(!treeEmpty(t));

    // The last thing goes first.
    assert(treeUndo(t) && t.things == 3 && t.thing[2].thing == TREE_PRESENT);

    // A bead at the finger, then one every sixth cell, however the way there is divided.
    t = {};
    TreePen pen = {};
    assert(treeDraw(t, pen, 10, 50, 100, true, everywhere) == TREE_MORE && t.beads == 1 && t.garlands == 1);
    assert(treeDraw(t, pen, 13, 50, 110, false, everywhere) == TREE_SAME && t.beads == 1);
    assert(treeDraw(t, pen, 40, 50, 120, false, everywhere) == TREE_MORE && t.beads == 6);
    for (int i = 0; i < t.beads; i++)
        assert(abs(t.bead[i].x - (10 + 6 * i)) <= 1 && t.bead[i].y == 50);
    // Diagonally, and with long gaps: never closer than that.
    treeDraw(t, pen, 90, 110, 130, false, everywhere);
    for (int i = 1; i < t.beads; i++)
        assert(hypot(t.bead[i].x - t.bead[i - 1].x, t.bead[i].y - t.bead[i - 1].y) > 4.5);

    // A finger that was lost goes on with the same garland, soon and near. Otherwise it's a new one.
    treeDraw(t, pen, 100, 100, 1000, true, everywhere);
    assert(t.garlands == 1);
    treeDraw(t, pen, 100, 95, 2100, true, everywhere); // too late
    assert(t.garlands == 2);
    treeDraw(t, pen, 30, 95, 2200, true, everywhere); // too far
    assert(t.garlands == 3);
    const int beads = t.beads;
    treeHang(t, TREE_BALL, 60, 70, 17, 20);
    treeDraw(t, pen, 33, 95, 2300, true, everywhere); // something else hangs since
    assert(t.garlands == 4 && t.beads == beads + 1);

    // Undo: the garland, the ball, then the garland before that, whole.
    assert(treeUndo(t) && t.garlands == 3 && t.things == 1 && t.beads == beads);
    assert(treeUndo(t) && t.garlands == 3 && t.things == 0);
    assert(treeUndo(t) && t.garlands == 2 && t.beads == beads - 1);
    assert(treeUndo(t) && treeUndo(t) && treeEmpty(t) && t.beads == 0 && !treeUndo(t));

    // Only on the tree. A stroke beside it leaves nothing; one that comes back is still one garland.
    pen = {};
    assert(treeDraw(t, pen, 100, 20, 100, true, leftHalf) == TREE_SAME);
    assert(treeDraw(t, pen, 80, 20, 110, false, leftHalf) == TREE_SAME && treeEmpty(t));
    treeDraw(t, pen, 40, 20, 120, false, leftHalf);
    treeDraw(t, pen, 80, 30, 130, false, leftHalf);
    treeDraw(t, pen, 40, 40, 140, false, leftHalf);
    assert(t.garlands == 1 && t.beads > 4);
    for (int i = 0; i < t.beads; i++)
        assert(t.bead[i].x <= 60);
    // Far outside doesn't wrap round.
    treeDraw(t, pen, -80, -60, 150, false, everywhere);
    for (int i = 0; i < t.beads; i++)
        assert(t.bead[i].x < TREE_W && t.bead[i].y < TREE_H);

    // Full.
    t = {};
    for (int i = 0; i < TREE_MOST_THINGS; i++)
        assert(treeHang(t, (TreeThing)(i % 4), i, i + 20, 17, 20));
    assert(!treeHang(t, TREE_BALL, 50, 50, 17, 20) && t.things == TREE_MOST_THINGS);
    for (int i = 0; i < TREE_MOST_BEADS; i++) // each one a garland of its own
        assert(treeDraw(t, pen, 50, i % 2 ? 20 : 100, i * 10, true, everywhere) == TREE_MORE);
    assert(treeDraw(t, pen, 60, 60, 5000, true, everywhere) == TREE_FULL);
    assert(t.beads == TREE_MOST_BEADS && t.garlands == TREE_MOST_BEADS);
    uint8_t saved[TREE_BYTES + 1];
    Tree back;
    assert(treePack(t, saved) == TREE_BYTES && treeUnpack(back, saved, TREE_BYTES) && same(t, back));

    // What isn't a tree.
    assert(!treeUnpack(back, saved, TREE_BYTES - 1) && treeEmpty(back));
    assert(!treeUnpack(back, saved, 0) && !treeUnpack(back, saved, 3));
    t = {};
    int n = treePack(t, saved);
    assert(n == 4 && treeUnpack(back, saved, n) && treeEmpty(back));
    treeHang(t, TREE_MOA, 50, 50, 23, 26);
    pen = {};
    treeDraw(t, pen, 10, 50, 100, true, everywhere);
    treeDraw(t, pen, 40, 50, 110, false, everywhere);
    n = treePack(t, saved);
    assert(treeUnpack(back, saved, n) && same(t, back));
    for (int i = 0; i < 20000; i++) // damaged: refused, or something that can be drawn
    {
        uint8_t bad[TREE_BYTES];
        memcpy(bad, saved, n);
        bad[rand() % n] = rand();
        if (!treeUnpack(back, bad, n))
        {
            assert(treeEmpty(back));
            continue;
        }
        int sum = 0;
        for (int g = 0; g < back.garlands; g++)
            sum += back.garland[g].beads;
        assert(sum == back.beads);
        for (int k = 0; k < back.things; k++)
            assert(back.thing[k].thing < TREE_THINGS && back.thing[k].thing != TREE_GARLAND);
        while (treeUndo(back)) {}
        assert(treeEmpty(back) && back.beads == 0);
    }
    puts("tree: all tests passed");
}
