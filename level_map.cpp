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

static void nodeAt(int i, int *x, int *y) // its middle
{
    static const int8_t UP[MAP_NODES] = {0, 3, -1, 2, -1, 3, 0, 2, 0, 3, -1, 1};
    const int row = i / COLUMNS, along = i % COLUMNS;
    *x = 28 + 48 * (row % 2 ? COLUMNS - 1 - along : along);
    *y = 57 + 40 * row - UP[i];
}

static_assert(T_SPOT_0 + SPOT_MAP_PLAY <= 255, "a button's number is a byte");

void pageMap(const LevelMap &m)
{
    const uint8_t ink = pxInk();
    char text[12];
    pxHeader(m.title, T_BACK, !m.cups);
    snprintf(text, sizeof(text), "%d", m.total);
    pxText(PX_TITLE, text, 190, 30, ink, PX_RIGHT);
    pxSprite(SP_MATHS_POINT_STAR, 190 - pxTextWidth(PX_TITLE, text) - 5 - pxSpriteWidth(SP_MATHS_POINT_STAR), 17, ink);

    for (int i = 0; i < m.count; i++) // the path, thicker where she has been
    {
        int x0, y0, x1, y1;
        nodeAt(i, &x0, &y0);
        if (i + 1 < m.count)
            nodeAt(i + 1, &x1, &y1);
        else if (m.cups) // on to the big cup
            nodeAt(i + 1, &x1, &y1);
        else
            break;
        const int steps = max(abs(x1 - x0), abs(y1 - y0)) / 6, size = m.node[i].done ? 4 : 2;
        for (int k = 1; k < steps; k++)
            pxBox(x0 + (x1 - x0) * k / steps - size / 2, y0 + (y1 - y0) * k / steps - size / 2, size, size, ink, size > 2);
    }
    static const struct { uint8_t x, bottom; } THINGS[] = {{52, 53}, {148, 53}, {100, 93}, {52, 134}, {148, 134}};
    for (const auto &t : THINGS)
        if (!m.cups || t.x != 148 || t.bottom < 100)
            drawScenery(m.scenery, t.x, t.bottom, ink);
    if (m.cups)
    {
        int x, y;
        nodeAt(m.count, &x, &y);
        const bool all = m.node[m.count - 1].done;
        pxSprite(all ? SP_MATHS_CUP_34 : SP_MATHS_CUP_34_EMPTY, x + 8, y - 17, ink, paper());
    }

    for (int i = 0; i < m.count; i++)
    {
        const auto &n = m.node[i];
        const uint8_t id = n.open ? T_SPOT_0 + i : 0;
        const bool here = i == m.here;
        const int W = here ? 30 : 26, H = here ? 26 : 22;
        int cx, cy;
        nodeAt(i, &cx, &cy);
        const int x = cx - W / 2, y = cy - H / 2;
        pxRect(x - 1, y - 1, W + 2, H + 2, paper());
        snprintf(text, sizeof(text), "%d", m.first + i);
        if (!n.open)
            pxIcon(IC_LOCK, cx, cy, ink);
        else
        {
            PxFace f = pxButton(x, y, W, H, here ? PX_DARK : PX_LIGHT, id, true);
            const float middle = pxMid(y, H, f.d);
            if (m.cups)
            {
                const PxSprite cup = n.done ? SP_MATHS_CUP_14 : SP_MATHS_CUP_14_EMPTY;
                pxSprite(cup, cx - pxSpriteWidth(cup) / 2, (int)lrintf(middle - pxSpriteHeight(cup) / 2.0f), f.ink, 7 - f.ink);
            }
            else if (here)
                pxStarFace(cx, middle, f.ink);
            else
                pxTextMid(PX_TITLE, text, cx, middle, f.ink);
            pxArea(cx - 23, cy - 18, 46, 38, id, true); // more than what's seen
        }
        // Below: the stars, and the number where it isn't on the plate
        const int under = cy + (here ? 14 : 12);
        const int STAR = 11; // from one to the next
        const bool number = m.cups, stars = n.open;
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
    const int left = m.before ? 10 + WAY + GAP : 10, right = m.after ? 190 - WAY - GAP : 190;
    pxTextButton(left, 163, right - left, 27, m.button, T_SPOT_0 + SPOT_MAP_PLAY, IC_PLAY, PX_DARK);
}
