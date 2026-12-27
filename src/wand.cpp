#include "wand.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static const real PI_ = 3.14159265358979323846;

struct Step // the line, a cell at a time
{
    real x, y, a; // which way it goes there
};
static const int MOST_STEPS = WAND_LENGTH + 200;

static int walk(const Spot *p, int n, Step *out)
{
    int count = 0;
    real t = 0;
    for (int i = 0; i + 1 < n; i++)
    {
        const Spot a = p[i], b = p[i + 1];
        const real d = hypot(b.x - a.x, b.y - a.y);
        for (; t < d && count < MOST_STEPS; t += 1)
            out[count++] = {a.x + (b.x - a.x) * t / d, a.y + (b.y - a.y) * t / d, 0};
        t -= d;
    }
    // From three steps back to three steps on.
    for (int i = 0; i < count; i++)
    {
        const Step &a = out[i < 3 ? 0 : i - 3], &b = out[i + 3 < count ? i + 3 : count - 1];
        out[i].a = atan2(b.y - a.y, b.x - a.x);
    }
    return count;
}

class Dice // the same stroke always gives the same drawing
{
public:
    explicit Dice(int seed) : v((uint32_t)(seed * 7919 + 104729) & 0x7FFFFFFF) { next(); }
    real next() // 0 up to, not including, 1
    {
        v = (v * 1103515245u + 12345u) & 0x7FFFFFFF;
        return (real)(v >> 8) / 8388608;
    }
    real between(real a, real b) { return a + (b - a) * next(); }
    int pick(int n) { return next() * n; }

private:
    uint32_t v;
};

// ---- Small parts ---------------------------------------------------------------------------------

static int ring(Spot *p, real x, real y, real r, real from = 0, real to = 360, int n = 22)
{
    for (int i = 0; i <= n; i++)
    {
        const real a = (from + (to - from) * i / n) * PI_ / 180;
        p[i] = {x + r * cos(a), y + r * sin(a)};
    }
    return n + 1;
}

static void dot(Ink &ink, real x, real y, real r, Fill fill = FILL_BLACK, real edge = 0)
{
    Spot p[23];
    ink.shape(p, ring(p, x, y, r) - 1, fill, edge);
}

static void line(Ink &ink, real x0, real y0, real x1, real y1, real width)
{
    const Spot p[] = {{x0, y0}, {x1, y1}};
    ink.line(p, 2, width, FILL_BLACK);
}

static void leaf(Ink &ink, real x, real y, real a, real l, real w, Fill fill, real edge)
{
    Spot p[18];
    for (int k = 0; k < 18; k++)
    {
        const int i = k < 9 ? k : 17 - k;
        const real t = i / (real)8, u = w * sin(PI_ * pow(t, (real).8)) * (k < 9 ? 1 : -1);
        p[k] = {x + l * t * cos(a) - u * sin(a), y + l * t * sin(a) + u * cos(a)};
    }
    ink.shape(p, 18, fill, edge);
}

static void flower(Ink &ink, real x, real y, real r, real turn)
{
    Spot p[48];
    for (int i = 0; i < 48; i++)
    {
        const real t = i * 2 * PI_ / 48, q = r * ((real).78 + (real).22 * cos(5 * t));
        p[i] = {x + q * cos(t + turn), y + q * sin(t + turn)};
    }
    ink.shape(p, 48, FILL_WHITE, 1.3);
    dot(ink, x, y, r * (real).3);
}

static void box(Ink &ink, real x0, real y0, real x1, real y1, Fill fill, real edge)
{
    const Spot p[] = {{x0, y1}, {x0, y0}, {x1, y0}, {x1, y1}};
    ink.shape(p, 4, fill, edge);
}

// ---- The six pens --------------------------------------------------------------------------------

// The whole line, as it is.
static void along(Ink &ink, const Step *w, int n, Spot *room, const real *widths, int count)
{
    for (int i = 0; i < n; i++)
        room[i] = {w[i].x, w[i].y};
    for (int i = 0; i < count; i++)
        ink.line(room, n, widths[i], i % 2 ? FILL_WHITE : FILL_BLACK);
}

static void vine(Ink &ink, const Step *w, int n, Spot *room)
{
    const int STEP = 8, FLOWER_EVERY = 5;
    const real WIDTH = 1.8;
    along(ink, w, n, room, &WIDTH, 1);
    for (int pass = 0; pass < 2; pass++) // the flowers last
    {
        for (int k = 0, i = STEP / 2; i < n - 2; k++, i += STEP)
        {
            const real x = w[i].x, y = w[i].y, a = w[i].a;
            const int s = k % 2 ? 1 : -1;
            const bool blooms = k % FLOWER_EVERY == FLOWER_EVERY - 1;
            if (!blooms && !pass)
                leaf(ink, x, y, a + s * (real).95, 9, 2.7, k % 3 ? FILL_BLACK : FILL_WHITE, 1.2);
            if (blooms && pass)
            {
                const real b = a + s * (real)1.2;
                line(ink, x, y, x + 7 * cos(b), y + 7 * sin(b), 1.3);
                flower(ink, x + 11 * cos(b), y + 11 * sin(b), 5.5, b);
            }
        }
        if (pass)
            break;
        const Step &e = w[n - 1];
        Spot curl[20];
        for (int t = 0; t < 20; t++)
        {
            const real r = 5 - t * (real).225, b = e.a + t * (real).3;
            curl[t] = {e.x - 5 * sin(e.a) + r * sin(b), e.y + 5 * cos(e.a) - r * cos(b)};
        }
        ink.line(curl, 20, 1.6, FILL_BLACK);
    }
}

static void grass(Ink &ink, const Step *w, int n, int seed)
{
    Dice dice(seed);
    for (int i = 0; i < n; i++)
    {
        const real x = w[i].x, y = w[i].y;
        if (i % 2 == 0)
        {
            const real h = dice.between(4, 11), l = dice.between(-3, 3);
            const Spot p[] = {{x, y + 1}, {x + l * (real).4, y - h * (real).6}, {x + l, y - h}};
            ink.line(p, 3, 1.1, FILL_BLACK);
        }
        if (i % 23 == 11)
        {
            const real h = dice.between(14, 22), l = dice.between(-3, 3);
            line(ink, x, y, x + l, y - h, 1.2);
            flower(ink, x + l, y - h - 2, 5, dice.between(0, 1));
        }
    }
}

// They stand upright on the line, from left to right whichever way she draws.
static void houses(Ink &ink, const Step *w, int n, int seed)
{
    static const int KINDS = 5, HEIGHT[KINDS] = {20, 31, 25, 38, 17}, WIDTH[] = {11, 13, 15, 17};
    static const Fill WALL[KINDS] = {FILL_WHITE, FILL_CHECKED, FILL_BLACK, FILL_WHITE, FILL_DOTTED};
    // The lowest the line goes in each column. (The finger can't go far beside the paper.)
    const int BESIDE = 60, COLUMNS = PAPER_N + 2 * BESIDE;
    real low[COLUMNS];
    bool there[COLUMNS] = {};
    int first = COLUMNS, end = -1;
    for (int i = 0; i < n; i++)
    {
        const int c = (int)floor(w[i].x) + BESIDE;
        if (c < 0 || c >= COLUMNS)
            continue;
        low[c] = there[c] ? fmax(low[c], w[i].y) : w[i].y;
        there[c] = true;
        first = c < first ? c : first, end = c > end ? c : end;
    }
    for (int c = first + 1; c <= end; c++)
        if (!there[c])
            low[c] = low[c - 1];

    Dice dice(seed);
    for (int at = first, last = -1; at == first || at + 10 <= end;)
    {
        const int wide = WIDTH[dice.pick(4)];
        real ground = low[at < end ? at : end];
        for (int c = at; c <= at + wide && c <= end; c++)
            ground = fmax(ground, low[c]);
        int kind = dice.pick(last < 0 ? KINDS : KINDS - 1);
        if (last >= 0 && kind >= last) // not the same as the one before
            kind++;
        last = kind;
        const real x0 = at - BESIDE, x1 = x0 + wide, y = rint(ground), t = y - HEIGHT[kind], c = (x0 + x1) / 2;
        const real EDGE = 1.2;
        const Fill light = kind == 1 || kind == 2 ? FILL_WHITE : FILL_BLACK;
        box(ink, x0, t, x1, y, WALL[kind], EDGE);
        if (kind == 0 || kind == 4)
        {
            const Spot roof[] = {{x0 - (real)1.5, t}, {c, t - 9}, {x1 + (real)1.5, t}};
            ink.shape(roof, 3, kind ? FILL_CHECKED : FILL_BLACK, EDGE);
        }
        else if (kind == 1)
        {
            const real a = x0 + wide * (real).3, b = x0 + wide * (real).7;
            const Spot roof[] = {{x0, t}, {x0, t - 4}, {a, t - 4}, {a, t - 9}, {b, t - 9}, {b, t - 4}, {x1, t - 4}, {x1, t}};
            ink.shape(roof, 8, FILL_WHITE, EDGE);
        }
        else if (kind == 2)
        {
            Spot roof[17];
            for (int i = 0; i < 17; i++)
                roof[i] = {c + wide / (real)2 * cos(i * PI_ / 16), t - 7 * sin(i * PI_ / 16)};
            ink.shape(roof, 17, FILL_WHITE, EDGE);
        }
        else
        {
            const Spot roof[] = {{x0, t}, {c, t - 15}, {x1, t}};
            ink.shape(roof, 3, FILL_CHECKED, EDGE);
            line(ink, c, t - 15, c, t - 20, EDGE);
        }
        for (int v = t + 4; v < y - 8; v += 7)
            for (int side = 0; side < 2; side++)
            {
                const real u = x0 + wide * (side ? (real).72 : (real).28);
                box(ink, u - (real)1.6, v, u + (real)1.6, v + (real)3.4, light, 0);
            }
        box(ink, c - (real)1.8, y - (real)5.4, c + (real)1.8, y, light, 0);
        at += wide + 1;
    }
}

// The head is where she lifts the finger.
static void caterpillar(Ink &ink, const Step *w, int n)
{
    const int STEP = 8, head = n - 1, tail = head % STEP;
    for (int i = tail; i < head; i += STEP)
        for (int s = -2; s <= 2; s += 4)
            line(ink, w[i].x + s, w[i].y + 4, w[i].x + s - (real).6, w[i].y + 8, 1.3);
    for (int q = 0, i = tail; i < head; q++, i += STEP)
        dot(ink, w[i].x, w[i].y, 4.9, q % 2 ? FILL_WHITE : FILL_CHECKED, 1.3);
    const real x = w[head].x, y = w[head].y;
    line(ink, x - 2, y - 5, x - 4, y - 11, 1.2);
    line(ink, x + 2, y - 5, x + 4, y - 11, 1.2);
    dot(ink, x - 4, y - (real)11.5, 1.3);
    dot(ink, x + 4, y - (real)11.5, 1.3);
    dot(ink, x, y, 6.8, FILL_WHITE, 1.4);
    dot(ink, x - (real)2.6, y - (real)1.4, 1.2);
    dot(ink, x + (real)2.6, y - (real)1.4, 1.2);
    Spot mouth[9];
    ink.line(mouth, ring(mouth, x, y + (real).6, 3, 25, 155, 8), 1.1, FILL_BLACK);
}

static void rainbow(Ink &ink, const Step *w, int n, Spot *room)
{
    static const real WIDTHS[] = {17, 15, 10, 8, 3};
    along(ink, w, n, room, WIDTHS, 5);
}

static void paws(Ink &ink, const Step *w, int n)
{
    static const real TOES[][2] = {{1.6, -3.4}, {3.4, -1.2}, {3.4, 1.2}, {1.6, 3.4}};
    for (int k = 0, i = 4; i < n - 3; k++, i += 10)
    {
        const real a = w[i].a, c = cos(a), s = sin(a);
        const int side = k % 2 ? 4 : -4;
        const real x = w[i].x - side * s, y = w[i].y + side * c;
        const auto print = [&](real u, real v, real r) { dot(ink, x + u * c - v * s, y + u * s + v * c, r); };
        print(-1.4, 0, 2.7);
        for (const auto &toe : TOES)
            print(toe[0], toe[1], 1.25);
    }
}

bool wandDraw(Ink &ink, WandPen pen, const Spot *points, int n, int seed)
{
    if (n < 1 || n > WAND_POINTS)
        return false;
    const int CUT = 8 * WAND_POINTS, ROOM = CUT > MOST_STEPS ? CUT : MOST_STEPS;
    static Spot *room = nullptr;
    static Step *steps = nullptr;
    if (!room)
        room = (Spot *)malloc(ROOM * sizeof(Spot));
    if (!steps)
        steps = (Step *)malloc(MOST_STEPS * sizeof(Step));
    if (!room || !steps)
        return false;
    int count = n > 1 ? walk(room, smoothLine(points, n, room), steps) : 0;
    if (count < 12) // a tap, or hardly a line: as if she had drawn a level one there, or a small arch
    {
        real x = 0, y = 0;
        for (int i = 0; i < n; i++)
            x += points[i].x, y += points[i].y;
        x /= n, y /= n;
        const Spot level[] = {{x - 12, y}, {x + 12, y}};
        if (pen == WAND_RAINBOW)
            count = walk(room, ring(room, x, y, 14, 180, 360, 16), steps);
        else
            count = walk(level, 2, steps);
    }
    switch (pen)
    {
    case WAND_VINE: vine(ink, steps, count, room); break;
    case WAND_GRASS: grass(ink, steps, count, seed); break;
    case WAND_HOUSES: houses(ink, steps, count, seed); break;
    case WAND_CATERPILLAR: caterpillar(ink, steps, count); break;
    case WAND_RAINBOW: rainbow(ink, steps, count, room); break;
    default: paws(ink, steps, count);
    }
    return true;
}
