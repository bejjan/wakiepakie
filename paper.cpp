#include "paper.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static const real PI_ = 3.14159265358979323846, CENTRE = 75;

bool paperBlank(const Paper &p)
{
    for (const auto &row : p.black)
        for (uint8_t b : row)
            if (b)
                return false;
    return true;
}

static void set(uint8_t row[], int x, bool on)
{
    if (on)
        row[x / 8] |= 1 << (x % 8);
    else
        row[x / 8] &= ~(1 << (x % 8));
}

void paperPut(Paper &p, int x, int y, bool black)
{
    if (x < 1 || y < 1 || x > PAPER_N - 2 || y > PAPER_N - 2)
        return;
    set(p.black[y], x, black);
    set(p.touched[y], x, true);
}

static bool dark(Fill fill, int x, int y)
{
    switch (fill)
    {
    case FILL_BLACK:
        return true;
    case FILL_CHECKED:
        return (x + y) % 2 == 0;
    case FILL_DOTTED:
        return y % 4 == 0 && (x + y / 4 % 2 * 2) % 4 == 0;
    default:
        return false;
    }
}

// ---- Lines and shapes ----------------------------------------------------------------------------

// The cells of what's being drawn, and the rows and columns they're within. (Large things aren't static:
// the clock has little of that memory.)
typedef uint8_t Mask[PAPER_N][(PAPER_N + 7) / 8];
static uint8_t (*mask)[(PAPER_N + 7) / 8] = nullptr;
static int top, bottom, left, right;

static void clearMask()
{
    memset(mask, 0, sizeof(Mask));
    top = left = PAPER_N, bottom = right = 0;
}

static int least(int a, int b) { return a < b ? a : b; }
static int most(int a, int b) { return a > b ? a : b; }

static void grow(int x0, int y0, int x1, int y1)
{
    left = least(left, x0), top = least(top, y0), right = most(right, x1), bottom = most(bottom, y1);
}

Ink::Ink(Paper &paper, int copies) : paper(paper), copies(copies)
{
    if (!mask)
        mask = (uint8_t(*)[(PAPER_N + 7) / 8])malloc(sizeof(Mask));
    if (!mask) // no memory: nothing is drawn
        this->copies = 0;
    for (int i = 0; copies > 2 && i < copies / 2; i++)
    {
        const real a = 4 * PI_ * i / copies;
        c[i] = cos(a), s[i] = sin(a);
    }
}

Spot Ink::copy(Spot p, int i) const
{
    if (copies <= 2)
        return i ? Spot{2 * CENTRE - p.x, p.y} : p;
    const real m = i % 2 ? -1 : 1, C = c[i / 2], S = s[i / 2];
    return {CENTRE + m * (p.x - CENTRE) * C - (p.y - CENTRE) * S, CENTRE + m * (p.x - CENTRE) * S + (p.y - CENTRE) * C};
}

// Every cell whose middle is at most r from the line from a to b.
void Ink::add(Spot a, Spot b, real r)
{
    const real dx = b.x - a.x, dy = b.y - a.y, q = dx * dx + dy * dy;
    const int y0 = most(0, floor(fmin(a.y, b.y) - r)), y1 = least(PAPER_N, floor(fmax(a.y, b.y) + r) + 1);
    const int x0 = most(0, floor(fmin(a.x, b.x) - r)), x1 = least(PAPER_N, floor(fmax(a.x, b.x) + r) + 1);
    if (x0 >= x1 || y0 >= y1)
        return;
    grow(x0, y0, x1, y1);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            uint8_t &byte = mask[y][x / 8];
            const uint8_t bit = 1 << (x % 8);
            if (byte & bit) // most are there already: the line's points are close together
                continue;
            const real px = x + (real).5 - a.x, py = y + (real).5 - a.y;
            real t = q ? (px * dx + py * dy) / q : 0;
            t = t < 0 ? 0 : t > 1 ? 1 : t;
            const real ex = px - t * dx, ey = py - t * dy;
            if (ex * ex + ey * ey <= r * r)
                byte |= bit;
        }
}

void Ink::put(Fill fill)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++)
            if (paperBit(mask[y], x))
            {
                paperPut(paper, x, y, dark(fill, x, y));
                if (fill == FILL_ERASE)
                    set(paper.touched[y], x, false);
            }
}

void Ink::line(const Spot *p, int n, real width, Fill fill, bool closed)
{
    if (!copies)
        return;
    // The copies of a line look the same in any order, so they're all put at once.
    clearMask();
    for (int i = 0; i < copies; i++)
    {
        Spot a = copy(p[0], i);
        const Spot first = a;
        if (n == 1)
            add(a, a, width / 2);
        for (int k = 1; k < n; k++)
        {
            const Spot b = copy(p[k], i);
            add(a, b, width / 2);
            a = b;
        }
        if (closed)
            add(a, first, width / 2);
    }
    put(fill);
}

void Ink::shape(const Spot *p, int n, Fill fill, real outline)
{
    const int MOST = 64;
    if (n > MOST)
        return;
    for (int i = 0; i < copies; i++)
    {
        Spot q[MOST];
        real low = PAPER_N, high = 0;
        for (int k = 0; k < n; k++)
        {
            q[k] = copy(p[k], i);
            low = fmin(low, q[k].y), high = fmax(high, q[k].y);
        }
        clearMask();
        // Every cell whose middle is inside.
        for (int y = most(0, floor(low)); y < least(PAPER_N, floor(high) + 1); y++)
        {
            const real v = y + (real).5;
            real at[MOST];
            int count = 0;
            for (int k = 0; k < n; k++)
            {
                const Spot a = q[k], b = q[(k + 1) % n];
                if ((a.y <= v) == (b.y <= v))
                    continue;
                const real x = a.x + (v - a.y) * (b.x - a.x) / (b.y - a.y);
                int j = count++;
                for (; j && at[j - 1] > x; j--)
                    at[j] = at[j - 1];
                at[j] = x;
            }
            for (int k = 0; k + 1 < count; k += 2)
                for (int x = most(0, floor(at[k])); x < least(PAPER_N, floor(at[k + 1]) + 1); x++)
                    if (at[k] <= x + (real).5 && x + (real).5 < at[k + 1])
                    {
                        mask[y][x / 8] |= 1 << (x % 8);
                        grow(x, y, x + 1, y + 1);
                    }
        }
        put(fill);
        if (!outline)
            continue;
        clearMask();
        for (int k = 0; k < n; k++)
            add(q[k], q[(k + 1) % n], outline / 2);
        put(FILL_BLACK);
    }
}

bool helpDot(int copies, int n, int *x, int *y)
{
    const int DOTS = 25, lines = copies; // two: up and down
    if (copies < 2 || n >= lines * DOTS)
        return false;
    // (always in doubles: the dots are places, and there are few of them)
    const double a = 2 * 3.14159265358979323846 * (n / DOTS) / copies, r = 4 + n % DOTS * 4;
    *x = 75 + r * sin(a), *y = 75 - r * cos(a);
    if (*x <= 2 || *x >= 147 || *y <= 2 || *y >= 147)
        *x = *y = -1; // beside the paper
    return true;
}

// ---- The pen -------------------------------------------------------------------------------------

static Spot between(Spot a, Spot b, real t)
{
    return {a.x * (1 - t) + b.x * t, a.y * (1 - t) + b.y * t};
}

int smoothLine(const Spot *in, int n, Spot *out)
{
    for (int i = 0; i < n; i++)
        out[i] = in[i];
    if (n < 2)
        return n;
    for (int times = 0; times < 3; times++)
    {
        // From the end, since the new points lie behind those they're made from.
        out[2 * n - 1] = out[n - 1];
        for (int i = n - 1; i > 0; i--)
        {
            const Spot a = out[i - 1], b = out[i];
            out[2 * i] = between(a, b, .75);
            out[2 * i - 1] = between(a, b, .25);
        }
        n *= 2;
    }
    return n;
}

void penStart(Pen &pen, real width, Fill fill)
{
    pen = {};
    pen.width = width, pen.fill = fill;
}

// Cutting corners leaves the middle between two points where it is, so the line from one middle to the
// next depends on nothing but the corner between them.
void penMove(Pen &pen, Ink &ink, Spot to)
{
    const Spot a = pen.last[0], b = pen.last[1];
    if (pen.points == 0)
        ink.line(&to, 1, pen.width, pen.fill);
    else if (pen.points == 1)
    {
        const Spot p[] = {b, between(b, to, .5)};
        ink.line(p, 2, pen.width, pen.fill);
    }
    else
    {
        // The same corners as in smoothLine(), but the ends are the middles: they lie on the line already.
        const Spot corner[] = {a, b, to};
        Spot p[24];
        smoothLine(corner, 3, p);
        p[7] = between(a, b, .5), p[16] = between(b, to, .5); // 8 to 15 are what's between the middles
        ink.line(p + 7, 10, pen.width, pen.fill);
    }
    pen.last[0] = b, pen.last[1] = to;
    pen.points = pen.points < 2 ? pen.points + 1 : 2;
}

void penTail(const Pen &pen, Ink &ink)
{
    if (pen.points < 2)
        return;
    const Spot p[] = {between(pen.last[0], pen.last[1], .5), pen.last[1]};
    ink.line(p, 2, pen.width, pen.fill);
}

// ---- Saving --------------------------------------------------------------------------------------

static const uint8_t VERSION = 1;
static const int HEADER = 3;

// How likely a cell is to be black (or touched) with these cells around it, from those seen so far.
struct Chance
{
    uint16_t p; // of 65536
    uint8_t seen;
};
static const int AROUND_BLACK = 1 << 11, AROUND_TOUCHED = 1 << 5;
struct Work
{
    Paper same;
    Chance chances[AROUND_BLACK + AROUND_TOUCHED];
};

// Writes or reads one yes or no after the other: each takes its share of what's left between low and high.
class Coder
{
public:
    Coder(uint8_t *out, int room) : out(out), end(out + room), writes(true) {}
    Coder(const uint8_t *in, int size) : in(in), inEnd(in + size), writes(false)
    {
        for (int i = 0; i < 4; i++)
            next();
    }
    bool code(Chance &c, bool bit)
    {
        const uint32_t range = high - low, middle = low + (range >> 16) * c.p + ((range & 0xFFFF) * c.p >> 16);
        if (!writes)
            bit = value <= middle;
        if (bit)
            high = middle;
        else
            low = middle + 1;
        while (!((low ^ high) >> 24)) // the first byte is certain
        {
            if (writes)
                write(high >> 24);
            else
                next();
            low <<= 8, high = high << 8 | 255;
        }
        const int MOST_SEEN = 60, LEAST = 64;
        const int target = bit ? 65535 : 0;
        int p = c.p + (target - c.p) * 2 / (2 * c.seen + 3);
        c.p = p < LEAST ? LEAST : p > 65535 - LEAST ? 65535 - LEAST : p;
        c.seen += c.seen < MOST_SEEN;
        return bit;
    }
    int finish(const uint8_t *start) // 0: there wasn't room
    {
        write(low >> 24), write(low >> 16), write(low >> 8), write(low);
        return full ? 0 : out - start;
    }

private:
    void write(uint8_t b)
    {
        if (out == end)
            full = true;
        else
            *out++ = b;
    }
    void next() { value = value << 8 | (in < inEnd ? *in++ : 0); }
    uint8_t *out = nullptr, *end = nullptr;
    const uint8_t *in = nullptr, *inEnd = nullptr;
    const bool writes;
    bool full = false;
    uint32_t low = 0, high = 0xFFFFFFFF, value = 0;
};

static bool at(const uint8_t rows[][(PAPER_N + 7) / 8], int x, int y)
{
    return x > 0 && y > 0 && x < PAPER_N - 1 && paperBit(rows[y], x);
}

// Both ways: with a coder that writes, p stays as it is.
static void codePaper(Paper &p, Chance *chances, Coder &coder)
{
    // Those next to it, and those where the patterns repeat.
    static const int8_t NEAR[][2] = {{-1, 0}, {-2, 0}, {-4, 0}, {-1, -1}, {0, -1}, {1, -1}, {0, -2}, {-2, -4}, {0, -4}, {2, -4}, {0, -8}};
    for (int i = 0; i < AROUND_BLACK + AROUND_TOUCHED; i++)
        chances[i] = {32768, 0};
    for (int y = 1; y < PAPER_N - 1; y++)
        for (int x = 1; x < PAPER_N - 1; x++)
        {
            int around = 0;
            for (const auto &n : NEAR)
                around = around << 1 | at(p.black, x + n[0], y + n[1]);
            const bool black = coder.code(chances[around], paperBit(p.black[y], x));
            set(p.black[y], x, black);
            if (black) // then it's touched
            {
                set(p.touched[y], x, true);
                continue;
            }
            around = at(p.touched, x - 1, y) << 4 | at(p.touched, x, y - 1) << 3 | at(p.touched, x + 1, y - 1) << 2 |
                     at(p.black, x - 1, y) << 1 | at(p.black, x, y - 1);
            set(p.touched[y], x, coder.code(chances[AROUND_BLACK + around], paperBit(p.touched[y], x)));
        }
}

int paperPack(const Paper &p, uint8_t *out)
{
    Work *work = (Work *)malloc(sizeof(Work));
    if (!work)
        return 0;
    work->same = p;
    out[0] = VERSION, out[1] = p.strokes, out[2] = p.strokes >> 8;
    Coder coder(out + HEADER, PAPER_BYTES - HEADER);
    codePaper(work->same, work->chances, coder);
    free(work);
    const int size = coder.finish(out + HEADER);
    return size ? HEADER + size : 0;
}

bool paperUnpack(Paper &p, const uint8_t *saved, int size)
{
    memset(&p, 0, sizeof(p));
    if (size <= HEADER || saved[0] != VERSION)
        return false;
    Work *work = (Work *)malloc(sizeof(Work));
    if (!work)
        return false;
    p.strokes = saved[1] | saved[2] << 8;
    Coder coder(saved + HEADER, size - HEADER);
    codePaper(p, work->chances, coder);
    free(work);
    return true;
}
