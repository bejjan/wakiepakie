#include "bigfont.h"

#include "app.h"

static const BigGlyph *glyphFor(const BigFont &font, uint8_t c)
{
    if (c < font.first || c > font.last)
        return nullptr;
    return &font.glyphs[c - font.first];
}

int16_t bigTextWidth(const BigFont &font, const char *utf8, int16_t *left)
{
    char text[64];
    utf8ToLatin1(utf8, text, sizeof(text));
    int16_t cursor = 0, minX = 0, maxX = 0;
    bool any = false;
    for (const uint8_t *p = (const uint8_t *)text; *p; p++)
    {
        const BigGlyph *g = glyphFor(font, *p);
        if (!g)
            continue;
        if (g->w)
        {
            int16_t x0 = cursor + g->xOffset, x1 = x0 + g->w;
            minX = any ? min(minX, x0) : x0;
            maxX = any ? max(maxX, x1) : x1;
            any = true;
        }
        cursor += g->xAdvance;
    }
    if (left)
        *left = minX;
    return any ? maxX - minX : 0;
}

void bigPrint(const BigFont &font, const char *utf8, int16_t x, int16_t baseline, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        bigPrint(font, utf8, lay(x), lay(baseline), color);
        return;
    }
    char text[64];
    utf8ToLatin1(utf8, text, sizeof(text));
    for (const uint8_t *p = (const uint8_t *)text; *p; p++)
    {
        const BigGlyph *g = glyphFor(font, *p);
        if (!g)
            continue;
        const uint8_t *bits = font.bitmap + g->offset;
        const int16_t rowBytes = (g->w + 7) / 8;
        for (int16_t row = 0; row < g->h; row++)
        {
            const uint8_t *line = bits + row * rowBytes;
            int16_t runStart = -1;
            for (int16_t col = 0; col <= g->w; col++)
            {
                bool on = col < g->w && (line[col / 8] & (0x80 >> (col & 7)));
                if (on && runStart < 0)
                    runStart = col;
                else if (!on && runStart >= 0)
                {
                    fillRectF(x + g->xOffset + runStart, baseline + g->yOffset + row, col - runStart, 1, color);
                    runStart = -1;
                }
            }
        }
        x += g->xAdvance;
    }
}

void bigPrintCentered(const BigFont &font, const char *utf8, int16_t centerX, int16_t baseline, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        bigPrintCentered(font, utf8, lay(centerX), lay(baseline), color);
        return;
    }
    int16_t left;
    int16_t w = bigTextWidth(font, utf8, &left);
    if (w > SAFE_WIDTH)
        Serial.printf("WARN big text too wide: \"%s\" is %d px\n", utf8, w);
    bigPrint(font, utf8, centerX - w / 2 - left, baseline, color);
}
