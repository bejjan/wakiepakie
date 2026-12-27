// Bursts and speech bubbles as large as what they say (design Update 86). Their shapes are polygons
// at eight times the cells' size; a cell belongs to one when half of it does. The design's own script
// draws them this way (tools/shapes.py there), and they come out the same, cell for cell.
#include "pixel.h"

#include <string.h>

namespace
{
const int SUB = 8, MARGIN = 14; // (the bubble's: room for its tail)
const int CORNERS = 52;         // of a burst

struct Point
{
    int x, y; // in eighths of a cell
};

int floorDiv(int64_t a, int64_t b) // b > 0
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

// Fills the bits of one line of eighths, from x0 to x1.
void fillBits(uint8_t *line, int cells, int x0, int x1)
{
    x0 = x0 < 0 ? 0 : x0, x1 = x1 < cells * SUB ? x1 : cells * SUB - 1;
    if (x0 > x1)
        return;
    int first = x0 / SUB, last = x1 / SUB;
    uint8_t left = 0xFF << (x0 % SUB), right = 0xFF >> (SUB - 1 - x1 % SUB);
    if (first == last)
        left &= right;
    else
    {
        memset(line + first + 1, 0xFF, last - first - 1);
        line[last] |= right;
    }
    line[first] |= left;
}

// The polygon's cells, row by row: row(y, inside), with inside[x] for x < width.
template <typename Row> void forPolygon(const Point *p, int n, int width, int height, Row row)
{
    static uint8_t line[PX_N + 2 * MARGIN];
    static uint16_t sum[PX_N + 2 * MARGIN];
    static bool inside[PX_N + 2 * MARGIN];
    static uint8_t share[256]; // of 255, for the eighths in a byte
    if (!share[255])
        for (int i = 0; i < 256; i++)
            share[i] = (255 * __builtin_popcount(i) + SUB / 2) / SUB;
    int bottom = 0;
    for (int i = 0; i < n; i++)
        bottom = p[i].y > bottom ? p[i].y : bottom;
    for (int cy = 0; cy < height; cy++)
    {
        memset(sum, 0, sizeof(sum));
        for (int y = cy * SUB; y < (cy + 1) * SUB; y++)
        {
            memset(line, 0, sizeof(line));
            // Where the edges cross this line, times two: rounded down and up to whole eighths.
            struct Cross
            {
                int64_t at; // x * 2^16
                int start, end;
            } crosses[2 * CORNERS];
            int count = 0;
            for (int i = 0; i < n; i++)
            {
                Point a = p[i], b = p[(i + 1) % n];
                if (a.y == b.y)
                {
                    if (a.y == y)
                        fillBits(line, width, a.x < b.x ? a.x : b.x, a.x < b.x ? b.x : a.x);
                    continue;
                }
                int top = a.y < b.y ? a.y : b.y, low = a.y < b.y ? b.y : a.y;
                if (y < top || y > low)
                    continue;
                int64_t den = b.y - a.y, num = (int64_t)a.x * den + (int64_t)(y - a.y) * (b.x - a.x);
                if (den < 0)
                    den = -den, num = -num;
                Cross c = {num * 65536 / den, floorDiv(2 * num + den, 2 * den), -floorDiv(-(2 * num - den), 2 * den)};
                crosses[count++] = c;
                if (y == low && y < bottom) // a corner counts for both of its edges
                    crosses[count++] = c;
            }
            for (int i = 1; i < count; i++) // (a handful: from left to right)
                for (int k = i; k > 0 && crosses[k].at < crosses[k - 1].at; k--)
                {
                    Cross t = crosses[k];
                    crosses[k] = crosses[k - 1], crosses[k - 1] = t;
                }
            for (int i = 1; i < count; i += 2)
                fillBits(line, width, crosses[i - 1].start, crosses[i].end);
            for (int x = 0; x < width; x++)
                sum[x] += share[line[x]];
        }
        for (int x = 0; x < width; x++)
            inside[x] = (sum[x] + SUB / 2) / SUB > 127;
        row(cy, inside);
    }
}
} // namespace

void pxBurst(int w, int h, int y, bool dark, int middle)
{
    const int N = 11, OUTLINE = 2;
    const double DEPTH = 7 * .7;
    Point p[CORNERS];
    int n = 0;
    auto add = [&p, &n](double px, double py) { p[n++] = {(int)(px * SUB), (int)(py * SUB)}; };
    auto along = [w](int i) { return 9 + i * (w - 18) / (2.0 * N); };
    auto down = [DEPTH](int i) { return i % 2 ? DEPTH : 0; };
    for (int i = 0; i <= 2 * N; i++)
        add(along(i), down(i));
    add(w, h * .22), add(w - 9, h * .5), add(w, h * .78);
    for (int i = 2 * N; i >= 0; i--)
        add(along(i), h - down(i));
    add(0, h * .78), add(9, h * .5), add(0, h * .22);

    int x0 = middle - (w + 2 * OUTLINE) / 2 + OUTLINE, y0 = y + OUTLINE;
    for (int pass = 0; pass < 2; pass++) // the outline, grown by two cells each way, and the inside
        forPolygon(p, n, w, h, [=](int cy, const bool *inside) {
            for (int cx = 0, end; cx < w; cx = end + 1)
            {
                for (end = cx; end < w && inside[end]; end++)
                    ;
                if (end > cx && !pass)
                    pxRect(x0 + cx - OUTLINE, y0 + cy - OUTLINE, end - cx + 2 * OUTLINE, 2 * OUTLINE + 1, dark ? 7 : 0);
                else if (end > cx)
                    pxRect(x0 + cx, y0 + cy, end - cx, 1, dark ? 0 : 7);
            }
        });
}

void pxBubble(int x, int y, int w, int h, int baseX, int tipX, int tipY)
{
    int base = MARGIN + (tipY > y ? h - 3 : 3), at = MARGIN + baseX - x;
    const Point tail[] = {{(at - 5) * SUB, base * SUB}, {(at + 5) * SUB, base * SUB},
                          {(MARGIN + tipX - x) * SUB, (MARGIN + tipY - y) * SUB}};
    for (int pass = 0; pass < 2; pass++) // an outline of a cell, two below, and the inside
    {
        auto cells = [pass](int cx, int cy, int n) {
            if (pass)
                pxRect(cx, cy, n, 1, 7);
            else
                pxRect(cx - 1, cy - 1, n + 2, 4, 0);
        };
        for (int j = 0; j < h; j++)
        {
            int cut = j < 3 ? 3 - j : h - 1 - j < 3 ? 3 - (h - 1 - j) : 0;
            cells(x + cut, y + j, w - 2 * cut);
        }
        forPolygon(tail, 3, w + 2 * MARGIN, h + 2 * MARGIN + 4, [&](int cy, const bool *inside) {
            for (int cx = 0; cx < w + 2 * MARGIN; cx++)
                if (inside[cx])
                    cells(x + cx - MARGIN, y + cy - MARGIN, 1);
        });
    }
}

void pxTalk(int x, int y, int w, int h, int tail, bool right)
{
    const uint8_t paper = 7 - pxInk();
    pxBox(x, y, w, h, pxInk(), 4);
    pxBox(x + 1, y + 1, w - 2, h - 2, paper, 3);
    auto row = [&](int from, int n, int r, uint8_t ink) { pxRect(right ? x + from : x + w - from - n, y + tail + r, n, 1, ink); };
    for (int r = 0; r < 9; r++)
    {
        const int end = w + 8 - r;
        row(w - 1, end - w + 1, r, r ? paper : pxInk());
        row(end - 1, 1, r, pxInk());
    }
    row(w - 1, 1, 0, paper);
}

void pxDotted(int x, int y, int w, int h)
{
    for (int k = 0; k < w; k++)
        for (int j = 0; j < h; j += k && k < w - 1 ? h - 1 : 1)
            if ((j + k) % 4 == 0)
                pxRect(x + k, y + j, 1, 1, pxInk());
}
