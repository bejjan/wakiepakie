#include "level_map.h"

#include "app.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const int COLUMNS = 4;

// #: ink, o: paper
static const char *const SCENERY[MAP_SCENERIES][15] = {
    {"....###....", "..##ooo##..", ".#oo###oo#.", ".#o#####o#.", ".#oo###oo#.", "..##ooo##..", "....###....", ".....#.....",
     ".#...#...#.", ".##..#..##.", "..##.#.##..", "...#####...", ".....#....."},
    {"......#......", ".....###.....", "....#####....", "...###o###...", "....#####....", "...#######...", "..###o#####..",
     "...#######...", "..#####o###..", ".###########.", "......#......", "......#......", ".....###....."},
    {"..####.####..", ".######o####.", "###..####..##", "#...##o##...#", "...##.#.##...", "..##..#..##..", "......##.....",
     "......##.....", ".....##......", ".....##......", "....###......", ".###########."},
    {"......#........", ".....###.......", "....#ooo#......", "...#oo#oo#..#..", "...###o####o#..", "..#########oo#.",
     "..###########o#", ".##############", ".##############", "###############"},
    {"....#.......", "..#####.....", "..#o#o#.....", "..#####.####", "..#o#o#.#oo#", "..#####.####", "..#o#o#.#oo#", "..#####.####",
     "..#o#o#.#oo#", "..#####.####", "..##o##.#oo#", "..##o##.####"},
    {".....##.....", "....####....", "#...####...#", "##..#o##..##", "##..####..##", "##..##o#..##", "#######..###", ".######.###.",
     "....######..", "....####....", "....#o##....", "....####....", "..########.."},
    {"#.#.......#.#", "###..#.#..###", "#o#..###..#o#", "###.#####.###", "#############", "###o##o##o###", "#############", "#####ooo#####",
     "####ooooo####", "####ooooo####", "####ooooo####"},
    {"......####.....", "....##oooo##...", "...#oo##oooo#..", "...#ooooooo####", "..#oooooo##..##", "..#oooo##oo#.#.", ".##o###ooo###..",
     "##.##ooooo##...", "######oo##.....", ".....###......."},
};

static uint8_t paper() { return 7 - pxInk(); }

static void drawScenery(int which, int cx, int bottom, uint8_t ink)
{
    const char *const *rows = SCENERY[which % MAP_SCENERIES];
    int h = 0;
    while (h < 15 && rows[h])
        h++;
    const int w = strlen(rows[0]);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (rows[y][x] != '.')
                pxRect(cx - w / 2 + x, bottom - h + y, 1, 1, rows[y][x] == '#' ? ink : 7 - ink);
}

static const int STEP_X = 48, STEP_Y = 41, NODE_W = 28, NODE_H = 24;

static void nodeAt(int i, int *x, int *y) // its middle
{
    const int row = i / COLUMNS, along = i % COLUMNS;
    *x = 28 + STEP_X * (row % 2 ? COLUMNS - 1 - along : along);
    *y = 54 + STEP_Y * row;
}

// The place of a locked one: dots, two cells long and two apart.
static void drawDotted(int x, int y, int w, int h, uint8_t ink)
{
    for (int i = 3; i < w - 3; i += 4)
        pxRect(x + i, y, 2, 1, ink), pxRect(x + i, y + h - 1, 2, 1, ink);
    for (int i = 3; i < h - 3; i += 4)
        pxRect(x, y + i, 1, 2, ink), pxRect(x + w - 1, y + i, 1, 2, ink);
    for (int i = 0; i < 4; i++)
        pxRect(i % 2 ? x + w - 2 : x + 1, i / 2 ? y + h - 2 : y + 1, 1, 1, ink);
}

static_assert(T_SPOT_0 + SPOT_MAP_CUP <= 255, "a button's number is a byte");

void pageMap(const LevelMap &m)
{
    const uint8_t ink = pxInk();
    char text[12];
    pxHeader(m.title, T_BACK, !m.cups); // (from the maps of "Matte" it's back to its games)
    if (m.cups)
        snprintf(text, sizeof(text), "%d/%d", m.total, m.count);
    else
        snprintf(text, sizeof(text), "%d", m.total);
    pxText(PX_TITLE, text, 190, 30, ink, PX_RIGHT);
    const PxSprite what = m.cups ? SP_MATHS_CUP_14 : SP_MATHS_POINT_STAR;
    pxSprite(what, 190 - pxTextWidth(PX_TITLE, text) - 5 - pxSpriteWidth(what), 17, ink, paper());

    // The path, thicker where she has been: three dots along, and one down to the next row.
    for (int i = 0; i < m.count - !m.cups; i++) // (after the last one, on to the big cup)
    {
        int x0, y0, x1, y1;
        nodeAt(i, &x0, &y0);
        nodeAt(i + 1, &x1, &y1);
        const int size = m.node[i].done ? 4 : 2;
        auto dot = [&](int x, int y) { pxBox(x - size / 2, y - size / 2, size, size, ink, size > 2); };
        if (y1 > y0)
            pxRect(x0 - size / 2, y0 + 26, size, 2, ink); // (there's no room for more)
        for (int k = -1; k <= 1 && y1 == y0; k++)
            dot((x0 + x1) / 2 + 6 * k, y0);
    }
    if (m.cups)
    {
        int x, y;
        nodeAt(m.count, &x, &y);
        const bool all = m.total == m.count;
        pxSprite(all ? SP_MATHS_CUP_34 : SP_MATHS_CUP_34_EMPTY, x - 9, y - 14, ink, paper());
        if (all)
            pxArea(x - 19, y - 18, 60, 40, T_SPOT_0 + SPOT_MAP_CUP, true);
    }

    for (int i = 0; i < m.count; i++)
    {
        const auto &n = m.node[i];
        const uint8_t id = n.open || m.cups ? T_SPOT_0 + i : 0; // (in "Matte" she can look at a locked one)
        const bool here = i == m.here;
        int cx, cy;
        nodeAt(i, &cx, &cy);
        const int x = cx - NODE_W / 2, y = cy - NODE_H / 2;
        snprintf(text, sizeof(text), "%d", m.first + i);
        if (!n.open && !here)
            drawDotted(x, y, NODE_W, NODE_H, ink), pxIcon(IC_LOCK, cx, cy, ink);
        else
        {
            PxFace f = pxButton(x, y, NODE_W, NODE_H, here ? PX_DARK : PX_LIGHT, id, true);
            const float middle = pxMid(y, NODE_H, f.d);
            if (!n.open)
                pxIcon(IC_LOCK, cx, middle, f.ink);
            else if (m.cups)
            {
                const PxSprite cup = n.done ? SP_MATHS_CUP_14 : SP_MATHS_CUP_14_EMPTY;
                pxSprite(cup, cx - pxSpriteWidth(cup) / 2, (int)lrintf(middle - pxSpriteHeight(cup) / 2.0f), f.ink, 7 - f.ink);
            }
            else if (here)
                pxStarFace(cx, middle, f.ink);
            else
                pxTextMid(PX_TITLE, text, cx, middle, f.ink);
        }
        if (id)
            pxArea(cx - 23, cy - 18, 46, 38, id, true); // more than what's seen
        // Below: the stars, and the number where it isn't on the plate
        const int under = cy + NODE_H / 2 + 1;
        const int STAR = 11; // from one to the next
        const bool number = m.cups, stars = n.open && !m.cups;
        const int wide = (number ? pxTextWidth(PX_LABEL, text) + (stars ? 3 : 0) : 0) + (stars ? 2 * STAR + 9 : 0);
        int at = cx - wide / 2;
        if (!wide)
            continue;
        pxRect(at - 1, under, wide + 2, 11, paper());
        if (number)
        {
            pxText(PX_LABEL, text, at, under + 10, ink);
            at += pxTextWidth(PX_LABEL, text) + 3;
        }
        for (int k = 0; k < 3 && stars; k++)
            if (n.stars >> k & 1)
                pxSprite(SP_MATHS_PRIZE_STAR, at + k * STAR, under + 1, ink);
            else
                pxRect(at + k * STAR + 3, under + 4, 3, 3, ink);
    }

    // To the maps before and after: an arrow and what grows there, so that it isn't taken for "back".
    const int WAY = 38, GAP = 3;
    auto way = [&](int x, bool after) {
        PxFace f = pxButton(x, 163, WAY, 27, PX_LIGHT, T_SPOT_0 + (after ? SPOT_MAP_AFTER : SPOT_MAP_BEFORE), true);
        pxIcon(after ? IC_FORWARD : IC_BACK, after ? x + WAY - 8 : x + 8, pxMid(163, 27, f.d), f.ink);
        drawScenery(m.scenery + (after ? 1 : -1), after ? x + 14 : x + WAY - 14, 183 + f.d, f.ink);
    };
    if (m.before)
        way(10, false);
    if (m.after)
        way(190 - WAY, true);
    if (m.list) // three steps of a podium
    {
        const PxFace f = pxButton(190 - WAY, 163, WAY, 27, PX_LIGHT, T_SPOT_0 + SPOT_MAP_LIST, true);
        static const uint8_t STEPS[] = {8, 13, 5};
        for (int i = 0; i < 3; i++)
            pxRect(190 - WAY / 2 - 10 + i * 7, 183 + f.d - STEPS[i], 6, STEPS[i], f.ink);
    }
    const int left = m.before ? 10 + WAY + GAP : 10, right = m.after || m.list ? 190 - WAY - GAP : 190;
    if (m.here < 0 || m.node[m.here].open)
        pxTextButton(left, 163, right - left, 27, m.button, T_SPOT_0 + SPOT_MAP_PLAY, IC_PLAY, PX_DARK);
    else // what it's called, but it can't be played yet
    {
        drawDotted(left, 163, right - left, 27, ink);
        pxGroup(left, right, pxMid(163, 27, 0), IC_LOCK, PX_LABEL, m.button, ink, 6);
    }
}
