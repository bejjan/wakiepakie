// Host tests for paper.cpp and wand.cpp: the design's 31 drawings, the pen while the finger moves, and what's saved.
//   c++ -std=c++17 -iquote src test/paper_test.cpp src/paper.cpp src/wand.cpp -o build/paper_test && build/paper_test
#include "wand.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// The design's rita/examples.json: what she touched, and a checksum of the paper in rita/examples/.
static const int PEN = -1;
static const struct Example
{
    const char *name;
    int copies, strokes;
    uint32_t sum;
} EXAMPLES[] = {
    {"vine", 1, 1, 0x040698FEu},
    {"vine_tap", 1, 1, 0x384731A1u},
    {"vine_back_and_three", 1, 3, 0xA0750079u},
    {"vine_mirror_10", 10, 1, 0x5240ECDAu},
    {"grass", 1, 1, 0x9F3A278Bu},
    {"grass_tap", 1, 1, 0x9425693Bu},
    {"grass_back_and_three", 1, 3, 0x64D2C521u},
    {"grass_mirror_10", 10, 1, 0x088EC795u},
    {"houses", 1, 1, 0xA251B1D9u},
    {"houses_tap", 1, 1, 0x3657400Au},
    {"houses_back_and_three", 1, 3, 0x3D7D0697u},
    {"houses_mirror_10", 10, 1, 0x178B381Du},
    {"caterpillar", 1, 1, 0x84CD47A4u},
    {"caterpillar_tap", 1, 1, 0xA103228Bu},
    {"caterpillar_back_and_three", 1, 3, 0xE22279F0u},
    {"caterpillar_mirror_10", 10, 1, 0xC1CB3CB4u},
    {"rainbow", 1, 1, 0xB650537Fu},
    {"rainbow_tap", 1, 1, 0xCF15E934u},
    {"rainbow_back_and_three", 1, 3, 0x8FE62EDFu},
    {"rainbow_mirror_10", 10, 1, 0xE21FFED1u},
    {"paws", 1, 1, 0x7D59A140u},
    {"paws_tap", 1, 1, 0x98128A2Du},
    {"paws_back_and_three", 1, 3, 0x22FF59E3u},
    {"paws_mirror_10", 10, 1, 0x7A3CD8CDu},
    {"vine_mirror_2", 2, 1, 0x8C2A9956u},
    {"vine_mirror_4", 4, 1, 0x01EB394Bu},
    {"vine_mirror_16", 16, 1, 0xAC0C530Fu},
    {"pen_3", 1, 5, 0x273B3929u},
    {"pen_6", 1, 5, 0xC1A02CB1u},
    {"pen_10", 1, 5, 0x58BC4D97u},
    {"pen_dot", 1, 3, 0x45BD3D69u},
};
static const struct Stroke // of the first one, then of the next
{
    int pen, width;
    Fill fill;
    int points;
    Spot at[5];
} STROKES[] = {
    {WAND_VINE, 0, FILL_BLACK, 5, {{20, 80}, {45, 60}, {75, 90}, {105, 70}, {130, 85}}},
    {WAND_VINE, 0, FILL_BLACK, 1, {{75, 80}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{130, 50}, {80, 60}, {20, 45}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{20, 140}, {75, 130}, {130, 142}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{75, 100}, {78, 70}, {74, 20}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_GRASS, 0, FILL_BLACK, 5, {{20, 80}, {45, 60}, {75, 90}, {105, 70}, {130, 85}}},
    {WAND_GRASS, 0, FILL_BLACK, 1, {{75, 80}}},
    {WAND_GRASS, 0, FILL_BLACK, 3, {{130, 50}, {80, 60}, {20, 45}}},
    {WAND_GRASS, 0, FILL_BLACK, 3, {{20, 140}, {75, 130}, {130, 142}}},
    {WAND_GRASS, 0, FILL_BLACK, 3, {{75, 100}, {78, 70}, {74, 20}}},
    {WAND_GRASS, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_HOUSES, 0, FILL_BLACK, 5, {{20, 80}, {45, 60}, {75, 90}, {105, 70}, {130, 85}}},
    {WAND_HOUSES, 0, FILL_BLACK, 1, {{75, 80}}},
    {WAND_HOUSES, 0, FILL_BLACK, 3, {{130, 50}, {80, 60}, {20, 45}}},
    {WAND_HOUSES, 0, FILL_BLACK, 3, {{20, 140}, {75, 130}, {130, 142}}},
    {WAND_HOUSES, 0, FILL_BLACK, 3, {{75, 100}, {78, 70}, {74, 20}}},
    {WAND_HOUSES, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_CATERPILLAR, 0, FILL_BLACK, 5, {{20, 80}, {45, 60}, {75, 90}, {105, 70}, {130, 85}}},
    {WAND_CATERPILLAR, 0, FILL_BLACK, 1, {{75, 80}}},
    {WAND_CATERPILLAR, 0, FILL_BLACK, 3, {{130, 50}, {80, 60}, {20, 45}}},
    {WAND_CATERPILLAR, 0, FILL_BLACK, 3, {{20, 140}, {75, 130}, {130, 142}}},
    {WAND_CATERPILLAR, 0, FILL_BLACK, 3, {{75, 100}, {78, 70}, {74, 20}}},
    {WAND_CATERPILLAR, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_RAINBOW, 0, FILL_BLACK, 5, {{20, 80}, {45, 60}, {75, 90}, {105, 70}, {130, 85}}},
    {WAND_RAINBOW, 0, FILL_BLACK, 1, {{75, 80}}},
    {WAND_RAINBOW, 0, FILL_BLACK, 3, {{130, 50}, {80, 60}, {20, 45}}},
    {WAND_RAINBOW, 0, FILL_BLACK, 3, {{20, 140}, {75, 130}, {130, 142}}},
    {WAND_RAINBOW, 0, FILL_BLACK, 3, {{75, 100}, {78, 70}, {74, 20}}},
    {WAND_RAINBOW, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_PAWS, 0, FILL_BLACK, 5, {{20, 80}, {45, 60}, {75, 90}, {105, 70}, {130, 85}}},
    {WAND_PAWS, 0, FILL_BLACK, 1, {{75, 80}}},
    {WAND_PAWS, 0, FILL_BLACK, 3, {{130, 50}, {80, 60}, {20, 45}}},
    {WAND_PAWS, 0, FILL_BLACK, 3, {{20, 140}, {75, 130}, {130, 142}}},
    {WAND_PAWS, 0, FILL_BLACK, 3, {{75, 100}, {78, 70}, {74, 20}}},
    {WAND_PAWS, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {WAND_VINE, 0, FILL_BLACK, 3, {{84, 62}, {95, 45}, {90, 25}}},
    {PEN, 3, FILL_BLACK, 5, {{20, 30}, {45, 10}, {75, 40}, {105, 20}, {130, 35}}},
    {PEN, 3, FILL_CHECKED, 5, {{20, 64}, {45, 44}, {75, 74}, {105, 54}, {130, 69}}},
    {PEN, 3, FILL_DOTTED, 5, {{20, 98}, {45, 78}, {75, 108}, {105, 88}, {130, 103}}},
    {PEN, 3, FILL_BLACK, 5, {{20, 132}, {45, 112}, {75, 142}, {105, 122}, {130, 137}}},
    {PEN, 3, FILL_WHITE, 2, {{75, 5}, {70, 145}}},
    {PEN, 6, FILL_BLACK, 5, {{20, 30}, {45, 10}, {75, 40}, {105, 20}, {130, 35}}},
    {PEN, 6, FILL_CHECKED, 5, {{20, 64}, {45, 44}, {75, 74}, {105, 54}, {130, 69}}},
    {PEN, 6, FILL_DOTTED, 5, {{20, 98}, {45, 78}, {75, 108}, {105, 88}, {130, 103}}},
    {PEN, 6, FILL_BLACK, 5, {{20, 132}, {45, 112}, {75, 142}, {105, 122}, {130, 137}}},
    {PEN, 6, FILL_WHITE, 2, {{75, 5}, {70, 145}}},
    {PEN, 10, FILL_BLACK, 5, {{20, 30}, {45, 10}, {75, 40}, {105, 20}, {130, 35}}},
    {PEN, 10, FILL_CHECKED, 5, {{20, 64}, {45, 44}, {75, 74}, {105, 54}, {130, 69}}},
    {PEN, 10, FILL_DOTTED, 5, {{20, 98}, {45, 78}, {75, 108}, {105, 88}, {130, 103}}},
    {PEN, 10, FILL_BLACK, 5, {{20, 132}, {45, 112}, {75, 142}, {105, 122}, {130, 137}}},
    {PEN, 10, FILL_WHITE, 2, {{75, 5}, {70, 145}}},
    {PEN, 3, FILL_BLACK, 1, {{30, 75}}},
    {PEN, 6, FILL_BLACK, 1, {{60, 75}}},
    {PEN, 10, FILL_BLACK, 1, {{90, 75}}},
};

static uint32_t sum(const Paper &p)
{
    uint32_t h = 2166136261u;
    for (int y = 1; y < PAPER_N - 1; y++)
        for (int x = 1; x < PAPER_N - 1; x++)
            h = (h ^ paperBit(p.black[y], x)) * 16777619u;
    return h;
}

static uint8_t saved[PAPER_BYTES];
static int comesBack(const Paper &p) // returns how much room it took
{
    static Paper back;
    const int size = paperPack(p, saved);
    assert(size > 0 && paperUnpack(back, saved, size));
    assert(!memcmp(&back, &p, sizeof(p)));
    return size;
}

int main()
{
    static Paper p, live;
    const Stroke *s = STROKES;
    for (const Example &e : EXAMPLES)
    {
        p = live = {};
        Ink ink(p, e.copies), moving(live, e.copies);
        bool pens = true;
        for (int i = 0; i < e.strokes; i++, s++)
        {
            p.strokes = live.strokes = i + 1;
            if (s->pen != PEN)
            {
                assert(wandDraw(ink, (WandPen)s->pen, s->at, s->points, i));
                pens = false;
                continue;
            }
            Spot line[40];
            ink.line(line, smoothLine(s->at, s->points, line), s->width, s->fill);
            // A point at a time, it's the same line.
            Pen pen;
            penStart(pen, s->width, s->fill);
            for (int k = 0; k < s->points; k++)
                penMove(pen, moving, s->at[k]);
            penTail(pen, moving);
        }
        if (sum(p) != e.sum)
            printf("%s isn't as drawn\n", e.name);
        assert(sum(p) == e.sum);
        assert(!pens || !memcmp(&p, &live, sizeof(p)));
        assert(!paperBlank(p) && comesBack(p) < 1000);
    }

    // An empty paper, one with nothing but white on it, and noise.
    p = {};
    assert(paperBlank(p) && comesBack(p) < 40);
    Ink white(p, 1);
    const Spot across[] = {{20, 20}, {120, 90}};
    white.line(across, 2, 10, FILL_WHITE);
    p.strokes = 700;
    assert(paperBlank(p) && paperBit(p.touched[20], 20) && !paperBit(p.touched[60], 20));
    // The eraser takes that away too, with the pen as with a whole line.
    white.line(across, 2, 12, FILL_ERASE);
    static const Paper NEW = {};
    assert(!memcmp(p.black, NEW.black, sizeof(p.black)) && !memcmp(p.touched, NEW.touched, sizeof(p.touched)));
    comesBack(p);
    srand(1);
    for (int y = 0; y < PAPER_N; y++) // (the edge is never drawn on)
        for (int x = 0; x < PAPER_N; x++)
            if (rand() % 4)
                paperPut(p, x, y, rand() % 2);
    comesBack(p);

    // Not a paper.
    assert(!paperUnpack(p, saved, 0) && !paperUnpack(p, saved, 3) && paperBlank(p) && !p.strokes);
    const int size = paperPack(p, saved);
    saved[0] = 99;
    assert(!paperUnpack(p, saved, size));
    // Cut short, or scrambled: it's a drawing of some kind, and nothing worse.
    for (int i = 0; i < 400; i++)
        saved[i] = i ? rand() : 1;
    assert(paperUnpack(p, saved, 400));

    // A line far beside the paper, as long as they get, with every pen and copy.
    static const int MIRRORS[] = {1, 2, 4, 10, 16};
    static Spot far[WAND_POINTS];
    for (int i = 0; i < WAND_POINTS; i++)
        far[i] = {(real)(rand() % 400 - 100), (real)(rand() % 400 - 100)};
    for (int pen = 0; pen < WAND_PENS; pen++)
        for (int copies : MIRRORS)
        {
            p = {};
            Ink ink(p, copies);
            assert(wandDraw(ink, (WandPen)pen, far, WAND_POINTS, 7));
            for (int k = 0; k < PAPER_N; k++)
                assert(!paperBit(p.touched[0], k) && !paperBit(p.touched[PAPER_N - 1], k) && !paperBit(p.touched[k], 0));
        }
    Ink ink(p, 1);
    assert(!wandDraw(ink, WAND_VINE, far, 0, 0));

    // The help lines: up and down, or as many as there are copies, all inside the paper.
    int x, y, dots = 0;
    for (int n = 0; helpDot(2, n, &x, &y); n++)
        if (x >= 0)
            assert(x == 75 && y > 2 && y < 147), dots++;
    assert(dots == 35);
    assert(!helpDot(1, 0, &x, &y) && !helpDot(16, 16 * 25, &x, &y) && helpDot(16, 16 * 25 - 1, &x, &y));

    printf("paper: all tests passed\n");
}
