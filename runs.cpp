#include "runs.h"

#include "app.h"

#include <string.h>

namespace
{
// Reads one run at a time: its kind (0 transparent, 1 white, 2 black) and length.
struct RunReader
{
    const uint8_t *p;
    uint8_t kind;
    bool first = true;

    explicit RunReader(const uint8_t *runs) : p(runs + 1), kind(pgm_read_byte(runs)) {}

    uint32_t next()
    {
        uint8_t v = pgm_read_byte(p++);
        if (!first)
            kind = (kind + 1 + (v >> 7)) % 3;
        first = false;
        v &= 0x7F;
        if (v < 120)
            return v + 1;
        if (v < 127)
            return 121 + ((uint32_t)(v - 120) << 8 | pgm_read_byte(p++));
        uint32_t n = (uint32_t)pgm_read_byte(p) << 8 | pgm_read_byte(p + 1);
        p += 2;
        return n + 1;
    }
};
} // namespace

void drawRuns(const uint8_t *runs, int16_t w, int16_t h, int16_t x, int16_t y, uint8_t zoom, int white, int black)
{
    if (!runs || w <= 0 || h <= 0)
        return;
    RunReader r(runs);
    const uint32_t total = (uint32_t)w * h;
    for (uint32_t i = 0; i < total;)
    {
        uint32_t len = r.next();
        int color = r.kind == 1 ? white : r.kind == 2 ? black : -1;
        uint32_t end = i + len > total ? total : i + len;
        // A run can cross row ends: its first partial row, whole rows as one block, its last part.
        for (uint32_t a = i; color >= 0 && a < end;)
        {
            int16_t row = a / w, col = a % w;
            if (col == 0 && end - a >= (uint32_t)w)
            {
                int16_t rows = (end - a) / w;
                fillRectF(x, y + row * zoom, w * zoom, rows * zoom, color);
                a += (uint32_t)rows * w;
            }
            else
            {
                int16_t n = end - a < (uint32_t)(w - col) ? end - a : w - col;
                fillRectF(x + col * zoom, y + row * zoom, n * zoom, zoom, color);
                a += n;
            }
        }
        i = end;
    }
}

void unpackRuns(const uint8_t *runs, int16_t w, int16_t h, uint8_t *mask, uint8_t *ink)
{
    const int16_t rowBytes = (w + 7) / 8;
    memset(mask, 0, rowBytes * h);
    memset(ink, 0, rowBytes * h);
    RunReader r(runs);
    const uint32_t total = (uint32_t)w * h;
    for (uint32_t i = 0; i < total;)
    {
        uint32_t len = r.next(), end = i + len > total ? total : i + len;
        if (r.kind)
            for (uint32_t a = i; a < end; a++)
            {
                int16_t row = a / w, col = a % w;
                uint8_t bit = 0x80 >> (col & 7);
                mask[row * rowBytes + col / 8] |= bit;
                if (r.kind == 2)
                    ink[row * rowBytes + col / 8] |= bit;
            }
        i = end;
    }
}

void drawRunsBitmap(const uint8_t *runs, int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawRuns(runs, w, h, lay(x), lay(y), 1, -1, c);
        return;
    }
    drawRuns(runs, w, h, x, y, 1, -1, c);
}
