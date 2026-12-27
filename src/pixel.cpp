#include "pixel.h"

#include "app.h"
#include "runs.h"

#include "art/pixel3_gen.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

using namespace pixel3;

uint8_t *pxCanvas = nullptr;
bool pxNight = false;
bool pxPlain = false;
uint8_t pxPressed = 0;

static uint8_t staysIds[32]; // a bit for each target id

static const int LIP = 2; // cells of edge below a raised plate

static int fl(float v)
{
    return (int)floorf(v);
}

static inline void put(int x, int y, uint8_t v)
{
    if (x >= 0 && x < PX_N && y >= 0 && y < PX_N)
        pxCanvas[y * PX_N + x] = v;
}

void pxRect(int x, int y, int w, int h, uint8_t gray)
{
    int x0 = x < 0 ? 0 : x, x1 = x + w > PX_N ? PX_N : x + w;
    if (x1 <= x0)
        return;
    for (int j = y < 0 ? 0 : y; j < y + h && j < PX_N; j++)
        memset(pxCanvas + j * PX_N + x0, gray, x1 - x0);
}

// How far in row j of a box's corner starts.
static int cornerStart(int cut, int j)
{
    if (cut < PX_ROUND)
        return max(0, cut - j);
    int r = cut - PX_ROUND;
    float up = r - j - 0.5f;
    return j < r ? (int)(r - sqrtf(r * r - up * up) + 0.5f) : 0;
}

void pxBoxPart(int x, int y, int w, int h, uint8_t gray, int cut, int px, int py, int pw, int ph)
{
    for (int j = max(0, py - y); j < h && y + j < py + ph; j++)
    {
        int k = max(cornerStart(cut, j), cornerStart(cut, h - 1 - j));
        int x0 = max(x + k, px), x1 = min(x + w - k, px + pw);
        pxRect(x0, y + j, x1 - x0, 1, gray);
    }
}

void pxBox(int x, int y, int w, int h, uint8_t gray, int cut)
{
    pxBoxPart(x, y, w, h, gray, cut, x, y, w, h);
}

void pxFrame(int x, int y, int w, int h, int cut, int thick, int insideCut, uint8_t gray)
{
    int inside = h - 2 * thick;
    for (int j = 0; j < h; j++)
    {
        int k = max(cornerStart(cut, j), cornerStart(cut, h - 1 - j)), i = j - thick;
        if (i < 0 || i >= inside)
        {
            pxRect(x + k, y + j, w - 2 * k, 1, gray);
            continue;
        }
        int n = thick + max(cornerStart(insideCut, i), cornerStart(insideCut, inside - 1 - i)) - k;
        pxRect(x + k, y + j, n, 1, gray);
        pxRect(x + w - k - n, y + j, n, 1, gray);
    }
}

void pxBoxTop(int x, int y, int w, int h, uint8_t gray, int cut)
{
    pxBoxPart(x, y, w, h + 2 * cut, gray, cut, x, y, w, h);
}

// ---- Text -------------------------------------------------------------------------------

static const FontData &font(PxFont f)
{
    return f == PX_TITLE ? FONT_JERSEY15 : f == PX_SMALL ? FONT_TINY5 : f == PX_NAME ? FONT_WAKIE7 : FONT_JERSEY10;
}

// The next character, and s moved past it.
static uint16_t next(const char *&s)
{
    uint8_t c = *s++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    uint32_t code = more == 3 ? c & 0x07 : more == 2 ? c & 0x0F : more ? c & 0x1F : c;
    while (more-- && (*s & 0xC0) == 0x80)
        code = code << 6 | (*s++ & 0x3F);
    return code > 0xFFFF ? '?' : code;
}

static const Glyph *glyph(const FontData &f, uint16_t code)
{
    int lo = 0, hi = f.count - 1;
    while (lo <= hi)
    {
        int mid = (lo + hi) / 2;
        if (f.glyphs[mid].code == code)
            return &f.glyphs[mid];
        if (f.glyphs[mid].code < code)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return nullptr;
}

// The first column with ink and the one after the last, from the pen's start.
static void inkSpan(const FontData &f, const char *s, int &l, int &r)
{
    l = 999, r = -999;
    int pen = 0;
    while (*s)
    {
        uint16_t c = next(s);
        const Glyph *g = c == ' ' ? nullptr : glyph(f, c);
        if (!g)
        {
            pen += f.space;
            continue;
        }
        if (pen + g->x + g->left < l)
            l = pen + g->x + g->left;
        if (pen + g->x + g->right > r)
            r = pen + g->x + g->right;
        pen += g->adv;
    }
    if (r < 0)
        l = r = 0;
}

int pxTextWidth(PxFont f, const char *s)
{
    int l, r;
    inkSpan(font(f), s, l, r);
    return r - l;
}

// Every cell of the letters, as cell(x, y).
template <typename Cell> static void forText(const FontData &f, const char *s, int pen, int y, Cell cell)
{
    while (*s)
    {
        uint16_t c = next(s);
        const Glyph *g = c == ' ' ? nullptr : glyph(f, c);
        if (!g)
        {
            pen += f.space;
            continue;
        }
        for (int j = 0; j < g->h; j++)
            for (int i = g->left; i < g->right; i++)
                if (f.rows[g->row + j] >> (15 - i) & 1)
                    cell(pen + g->x + i, y + g->y + j);
        pen += g->adv;
    }
}

// The letters, or (around) what shows around them: a cell each way and one more below.
static void drawText(const FontData &f, const char *s, int pen, int y, uint8_t gray, bool around)
{
    forText(f, s, pen, y, [gray, around](int cx, int cy) {
        if (around)
            pxRect(cx - 1, cy - 1, 3, 4, gray);
        else
            put(cx, cy, gray);
    });
}

static int penFor(const FontData &f, const char *s, float x, PxAlign align)
{
    int l, r;
    inkSpan(f, s, l, r);
    return align == PX_LEFT ? fl(x) - l : align == PX_RIGHT ? fl(x) - r : fl(x - (r - l) / 2.0f) - l;
}

void pxText(PxFont f, const char *s, float x, int y, uint8_t ink, PxAlign align)
{
    drawText(font(f), s, penFor(font(f), s, x, align), y, ink, false);
}

struct Extent
{
    int x0, y0, x1, y1;
};

static Extent extent(const FontData &f, const char *s) // of what's drawn, from the pen
{
    Extent e = {999, 999, -999, -999};
    forText(f, s, 0, 0, [&e](int x, int y) {
        e.x0 = min(e.x0, x), e.x1 = max(e.x1, x + 1), e.y0 = min(e.y0, y), e.y1 = max(e.y1, y + 1);
    });
    return e;
}

void pxTextSize(PxFont f, const char *s, int *w, int *h)
{
    const Extent e = extent(font(f), s);
    *w = max(0, e.x1 - e.x0), *h = max(0, e.y1 - e.y0);
}

void pxTextLarge(PxFont f, const char *s, float cx, float cy, int zoom, uint8_t ink)
{
    const Extent e = extent(font(f), s);
    const int left = fl(cx - (e.x1 - e.x0) * zoom / 2.0f + .5f), top = fl(cy - (e.y1 - e.y0) * zoom / 2.0f + .5f);
    forText(font(f), s, 0, 0, [=](int x, int y) { pxRect(left + (x - e.x0) * zoom, top + (y - e.y0) * zoom, zoom, zoom, ink); });
}

void pxPrint(PxFont f, const char *s, int cx, int y, int zoom, uint16_t color)
{
    int x0 = cx - pxTextWidth(f, s) * zoom / 2, l, r;
    inkSpan(font(f), s, l, r);
    forText(font(f), s, -l, 0, [=](int x, int j) { fillRectF(x0 + x * zoom, y + j * zoom, zoom, zoom, color); });
}

void pxTextMid(PxFont f, const char *s, float x, float cy, uint8_t ink, PxAlign align)
{
    int cap = font(f).cap;
    pxText(f, s, x, fl(cy - cap / 2.0f) + cap, ink, align);
}

void pxTitle(PxFont f, const char *s, float x, int y, PxAlign align)
{
    if (pxPlain)
    {
        pxText(f, s, x, y, pxInk(), align);
        return;
    }
    int pen = penFor(font(f), s, x, align);
    drawText(font(f), s, pen, y, 0, true);
    drawText(font(f), s, pen, y, 7, false);
}

const char *pxUpper(const char *s, char *out, int size)
{
    int n = 0;
    for (; *s && n < size - 1; s++)
    {
        uint8_t c = *s;
        if (c >= 'a' && c <= 'z')
            c -= 32;
        else if (n && (uint8_t)out[n - 1] == 0xC3 && c >= 0xA0 && c <= 0xBE && c != 0xB7)
            c -= 32; // å, ä, ö, é
        out[n++] = c;
    }
    out[n] = 0;
    return out;
}

void pxSmallLines(const char *text, float x, int y, int pitch, uint8_t ink, PxAlign align)
{
    char line[64], upper[64];
    while (*text)
    {
        int n = strcspn(text, "\n");
        snprintf(line, sizeof(line), "%.*s", n, text);
        pxText(PX_SMALL, pxUpper(line, upper, sizeof(upper)), x, y, ink, align);
        y += pitch;
        text += n + (text[n] == '\n');
    }
}

// ---- Icons and digits ---------------------------------------------------------------------

int pxIconWidth(PxIcon i)
{
    return ICONS[i].x1 - ICONS[i].x0;
}

void pxIcon(PxIcon i, float cx, float cy, uint8_t ink)
{
    const IconData &d = ICONS[i];
    int x = fl(cx - (d.x1 - d.x0) / 2.0f) - d.x0, y = fl(cy - (d.y1 - d.y0) / 2.0f) - d.y0;
    for (int j = d.y0; j < d.y1; j++)
        for (int k = d.x0; k < d.x1; k++)
            if (d.rows[j] >> (15 - k) & 1)
                put(x + k, y + j, ink);
}

void pxIconTwice(PxIcon i, int cx, int cy, uint8_t ink, bool smooth)
{
    const int N = 16;
    const uint16_t *rows = ICONS[i].rows;
    auto on = [rows](int x, int y) { return rows[constrain(y, 0, N - 1)] >> (N - 1 - constrain(x, 0, N - 1)) & 1; };
    // A quarter of a cell takes after the two beside it when they are alike, and the cell's other two aren't.
    auto quarter = [on, smooth](int x, int y) {
        int c = x / 2, r = y / 2, up = on(c, r - 1), down = on(c, r + 1), left = on(c - 1, r), right = on(c + 1, r);
        int side = x % 2 ? right : left;
        return smooth && up != down && left != right && side == (y % 2 ? down : up) ? side : on(c, r);
    };
    int x0 = 2 * N, y0 = 2 * N, x1 = 0, y1 = 0; // what's drawn of it
    for (int pass = 0; pass < 2; pass++)
        for (int y = 0; y < 2 * N; y++)
            for (int x = 0; x < 2 * N; x++)
                if (quarter(x, y))
                {
                    if (pass)
                        put(cx - (x1 - x0) / 2 + x - x0, cy - (y1 - y0) / 2 + y - y0, ink);
                    else
                        x0 = min(x0, x), x1 = max(x1, x + 1), y0 = min(y0, y), y1 = max(y1, y + 1);
                }
}

static const Numeral *numeral(uint16_t code)
{
    for (const Numeral &n : NUMERALS)
        if (n.code == code)
            return &n;
    return nullptr;
}

// The digits' own figures are in the light grays; darker ones are outline and extrusion.
static const uint8_t SOLID = 4;

static void drawGrays(const uint8_t *runs, int w, int h, int x, int y)
{
    for (int i = 0, end; i < w * h; i = end, runs++)
    {
        const uint8_t v = *runs >> 4;
        end = i + (*runs & 15) + 1;
        if (v < 8 && (!pxPlain || v >= SOLID))
            for (int k = i; k < end; k++)
                put(x + k % w, y + k / w, pxPlain ? pxInk() : v);
    }
}

static void drawSprite(PxSprite s, int x, int y, int zoom, uint8_t black, uint8_t white)
{
    const Sprite &p = SPRITES[s];
    RunReader r(p.runs);
    for (int i = 0, total = p.w * p.h; i < total;)
    {
        int end = i + r.next();
        while (i < end) // a row at a time
        {
            int k = i % p.w, n = min(end - i, p.w - k);
            if (r.kind)
                pxRect(x + k * zoom, y + i / p.w * zoom, n * zoom, zoom, r.kind == 1 ? white : black);
            i += n;
        }
    }
}

void pxSprite(PxSprite s, int x, int y, uint8_t black, uint8_t white)
{
    drawSprite(s, x, y, 1, black, white);
}

void pxSpriteTwice(PxSprite s, int cx, int cy, uint8_t black, uint8_t white)
{
    drawSprite(s, cx - SPRITES[s].w, cy - SPRITES[s].h, 2, black, white);
}

void pxSpritePart(PxSprite s, int x, int y, int w, int h, int top)
{
    const Sprite &p = SPRITES[s];
    const int left = (p.w - w) / 2;
    RunReader r(p.runs);
    for (int i = 0, total = p.w * p.h; i < total;)
        for (const int end = i + r.next(); i < end; i++)
        {
            const int k = i % p.w - left, j = i / p.w - top;
            if (r.kind && k >= 0 && k < w && j >= 0 && j < h)
                pxRect(x + k, y + j, 1, 1, r.kind == 1 ? 7 : 0);
        }
}

void pxSpriteInPlace(PxSprite s, int dy, uint8_t black, uint8_t white)
{
    pxSprite(s, SPRITES[s].x, SPRITES[s].y + dy, black, white);
}

void pxSpriteAside(PxSprite s, int dx, int dy)
{
    pxSprite(s, SPRITES[s].x + dx, SPRITES[s].y + dy);
}

int pxSpriteHeight(PxSprite s)
{
    return SPRITES[s].h;
}

int pxSpriteWidth(PxSprite s)
{
    return SPRITES[s].w;
}

int pxSpriteTop(PxSprite s)
{
    return SPRITES[s].y;
}

static void drawStanding(const GrayPicture &g, float cx, int bottom)
{
    drawGrays(g.runs, g.w, g.h, fl(cx - g.w / 2.0f + 0.5f), bottom - g.h);
}

void pxWear(PxWear w, float cx, int bottom)
{
    drawStanding(GARMENTS[w], cx, bottom);
}

void pxName(PxName n, int x, int y)
{
    drawGrays(TITLES[n].runs, TITLES[n].w, TITLES[n].h, x, y);
}

void pxThing(PxThing t, float cx, int bottom)
{
    drawStanding(THINGS[t], cx, bottom);
}

void pxCardHead(PxSprite s, float cx, int bottom, int x0, int x1)
{
    const Sprite &p = SPRITES[s];
    int x = fl(cx - (p.x + p.y) / 2.0f);
    x = x < x0 ? x0 : x;
    pxSprite(s, x > x1 - p.w ? x1 - p.w : x, bottom - p.h);
}

static void drawNumeral(const Numeral &n, int x, int y)
{
    drawGrays(n.runs, n.w, n.h, x + n.x, y - NUMERAL_MARGIN + n.y + pxPlain);
}

// Where the first digit goes for what's drawn to be centred on cx: with outlines and extrusion,
// or the figures alone in black and white.
static int centredDigits(const char *s, int gap, float cx, int firstGap)
{
    const Numeral *first = nullptr, *last = nullptr;
    int x = 0, lastX = 0;
    while (*s)
        if (const Numeral *n = numeral(next(s)))
        {
            first = first ? first : n;
            last = n, lastX = x;
            x += n->width + (n == first ? firstGap : gap);
        }
    if (!first)
        return 0;
    int l = first->x + (pxPlain ? first->left : 0), r = lastX + last->x + (pxPlain ? last->right : last->w);
    return fl(cx - (l + r) / 2.0f);
}

void pxBigDigits(const char *s, int y, int gap, float cx, int firstGap)
{
    int x = centredDigits(s, gap, cx, firstGap);
    const Numeral *first = nullptr;
    while (*s)
        if (const Numeral *n = numeral(next(s)))
        {
            first = first ? first : n;
            drawNumeral(*n, x, y);
            x += n->width + (n == first ? firstGap : gap);
        }
}

void pxBigTime(int hour, int minute, int y)
{
    const int GAP = 3;
    const Numeral *d[4] = {numeral('0' + hour / 10), numeral('0' + hour % 10), numeral('0' + minute / 10),
                           numeral('0' + minute % 10)};
    const Numeral &colon = *numeral(':');
    // The colon is where it is when "07:00" is centred.
    int at = centredDigits("07:00", GAP, 100, GAP) + numeral('0')->width + numeral('7')->width + 2 * GAP;
    int x1 = at - GAP - d[1]->width, x2 = at + colon.width + GAP;
    drawNumeral(*d[0], x1 - GAP - d[0]->width, y);
    drawNumeral(*d[1], x1, y);
    drawNumeral(colon, at, y);
    drawNumeral(*d[2], x2, y);
    drawNumeral(*d[3], x2 + d[2]->width + GAP, y);
}

// The longest start of text (whole letters) that fits in width, ".." after it if it was cut.
void pxFit(PxFont f, char *text, int width)
{
    if (pxTextWidth(f, text) <= width)
        return;
    size_t n = strlen(text);
    while (n > 0)
    {
        do
            n--;
        while (n > 0 && (text[n] & 0xC0) == 0x80);
        while (n > 0 && text[n - 1] == ' ')
            n--;
        text[n] = 0;
        char trial[96];
        snprintf(trial, sizeof(trial), "%s..", text);
        if (pxTextWidth(f, trial) <= width)
        {
            strcpy(text, trial); // (it was at least two letters longer)
            return;
        }
    }
}

// Widths for a row of keys filling total: each odd or even like its letter, so that it can sit
// right in the middle.
void pxKeyWidths(const int *ink, int n, int total, int gap, int *width)
{
    int room = total - gap * (n - 1), sum = 0;
    for (int i = 0; i < n; i++)
    {
        int each = room / n;
        width[i] = each - ((each - ink[i]) & 1);
        sum += width[i];
    }
    for (; room - sum >= 2; sum += 2)
    {
        int k = 0;
        for (int i = 1; i < n; i++)
            if (width[i] < width[k] || (width[i] == width[k] && ink[i] > ink[k]))
                k = i;
        width[k] += 2;
    }
    if (room > sum)
    {
        int k = 0;
        for (int i = 1; i < n; i++)
            if (ink[i] > ink[k])
                k = i;
        width[k]++;
    }
}

// ---- Plates ---------------------------------------------------------------------------------

struct Tone
{
    uint8_t face, light, shade, ink, lip, outline;
};
static const Tone TONES[3][2] = {{{6, 7, 4, 0, 2, 0}, {1, 1, 0, 7, 0, 7}},  // light: day, night
                                 {{2, 4, 1, 7, 0, 0}, {0, 0, 0, 7, 0, 7}},  // dark
                                 {{2, 4, 1, 7, 0, 0}, {6, 7, 4, 0, 2, 0}}}; // chosen: dark by day, the light day plate at night

// Pure black and white: buttons are outlined, with a thick lower edge; what's on, and actions, are filled.
static const Tone PLAIN[3] = {{7, 7, 7, 0, 0, 0},  // light
                              {0, 0, 0, 7, 7, 0},  // dark and chosen
                              {7, 7, 7, 0, 0, 7}}; // on a black page: a white rim

static PxFace plate(int x, int y, int w, int h, PxTone tone, bool pressed, bool flat, int cut)
{
    const Tone &t = pxPlain ? PLAIN[pxNight ? 2 : tone != PX_LIGHT] : TONES[tone][pxNight];
    int L = flat ? 0 : LIP;
    if (pressed) // sunk into its own socket, colours swapped, pure black and white
    {
        bool wasDark = t.ink == 7;
        pxBox(x, y, w, h, 0, cut + 1);
        pxBox(x + 1, y + 1 + L, w - 2, h - 2 - L, 7, cut);
        pxBox(x + 2, y + 2 + L, w - 4, h - 4 - L, wasDark ? 7 : 0, cut);
        if (wasDark && cut < PX_ROUND)
            pxRect(x + cut + 1, y + 1 + L, w - 2 * cut - 2, 1, 7);
        return {(uint8_t)(wasDark ? 0 : 7), L, true};
    }
    pxBox(x, y, w, h, t.outline, cut + 1);
    if (L)
    {
        if (cut < PX_ROUND)
            pxBox(x + 1, y + h - 2 - L - 3, w - 2, L + 4, t.lip, cut);
        else
            pxBox(x + 1, y + 1, w - 2, h - 2, t.lip, cut); // its corners need the whole height
    }
    int fh = h - L;
    pxBox(x, y, w, fh, t.outline, cut + 1);
    pxBox(x + 1, y + 1, w - 2, fh - 2, t.shade, cut);
    pxBox(x + 1, y + 1, w - 3, fh - 3, t.light, cut);
    pxBox(x + 2, y + 2, w - 4, fh - 4, t.face, cut > 1 ? cut - 1 : cut);
    return {t.ink, 0, false};
}

PxFace pxButton(int x, int y, int w, int h, PxTone tone, uint8_t id, bool stays, bool repeats, int cut)
{
    if (id)
        pxTarget(id, x, y, w, h, repeats);
    if (stays)
        staysIds[id / 8] |= 1 << (id % 8);
    return plate(x, y, w, h, tone, id && id == pxPressed, false, cut);
}

PxFace pxKey(int x, int y, int w, int h, bool down, PxTone tone, int cut)
{
    return plate(x, y, w, h, tone, down, false, cut);
}

PxFace pxPanel(int x, int y, int w, int h, PxTone tone)
{
    return plate(x, y, w, h, tone, false, true, 2);
}

float pxMid(int y, int h, int d, bool flat)
{
    return y + (h - (flat ? 0 : LIP)) / 2.0f + d;
}

bool pxStays(uint8_t id)
{
    return staysIds[id / 8] >> (id % 8) & 1;
}

void pxGroup(int x0, int x1, float cy, int icon, PxFont f, const char *text, uint8_t ink, int gap)
{
    int iw = icon >= 0 ? pxIconWidth((PxIcon)icon) : 0, tw = text ? pxTextWidth(f, text) : 0;
    bool both = icon >= 0 && text;
    int room = x1 - x0 - iw - tw - (both ? gap : 0);
    int extra = both ? room & 1 : 0; // the odd cell goes into the gap
    int x = x0 + fl((room - extra) / 2.0f);
    if (icon >= 0)
        pxIcon((PxIcon)icon, x + iw / 2.0f, cy, ink);
    if (text)
        pxTextMid(f, text, both ? x + iw + gap + extra : x, cy, ink, PX_LEFT);
}

void pxTextButton(int x, int y, int w, int h, const char *text, uint8_t id, int icon, PxTone tone, bool stays)
{
    PxFace p = pxButton(x, y, w, h, tone, id, stays);
    pxGroup(x, x + w, pxMid(y, h, p.d), icon, PX_LABEL, text, p.ink, 5);
}

void pxIconButton(int x, int y, int w, int h, PxIcon icon, uint8_t id, PxTone tone, bool stays, bool repeats)
{
    PxFace p = pxButton(x, y, w, h, tone, id, stays, repeats);
    pxIcon(icon, x + w / 2.0f, pxMid(y, h, p.d), p.ink);
}

void pxPill(int xr, float cy, const char *text, bool on)
{
    int w = pxTextWidth(PX_LABEL, text) + 8, x = xr - w, y = fl(cy - 7);
    uint8_t edge = 0, ink = on ? 7 : 0;
    if (pxPlain && pxCanvas[fl(cy) * PX_N + xr] == 0) // on a black plate: the negative of the pill for a white one
        edge = 7, ink = on ? 7 : 0, on = !on;
    pxBox(x, y, w, 14, edge, 2);
    if (!on)
        pxBox(x + 1, y + 1, w - 2, 12, 7 - edge, 1);
    if (!strcmp(text, "PÅ")) // its own art, with a lower ring that stays inside
        pxSprite(ink ? SP_PA_WHITE : SP_PA_BLACK, x + 4, y + 1);
    else
        pxText(PX_LABEL, text, x + 4, y + 12, ink);
}

void pxSwitch(int xr, float cy, bool on, uint8_t ink)
{
    // Black with a white knob on a light plate, the other way round on a dark one.
    uint8_t dark = ink ? 7 : 0, light = 7 - dark;
    int x = xr - 38, y = fl(cy - 8);
    pxBox(x, y, 38, 16, dark, 3);
    if (on)
        pxBox(x + 24, y + 2, 12, 12, light, 3);
    else
    {
        pxBox(x + 1, y + 1, 36, 14, light, 3);
        pxBox(x + 2, y + 2, 12, 12, dark, 3);
    }
    const char *text = tr(on ? S_COMMON_ON : S_COMMON_OFF);
    if (on && !strcmp(text, "PÅ"))
        pxSprite(light ? SP_PA_WHITE : SP_PA_BLACK, x + 5, y + 2);
    else if (on)
        pxText(PX_LABEL, text, x + 5, y + 13, light);
    else
        pxText(PX_LABEL, text, x + 25.5f, y + 13, dark, PX_CENTER);
}

void pxDot(int x, float cy, bool on, uint8_t ink)
{
    const int N = 15, y = fl(cy - N / 2.0f + .5f);
    pxBox(x, y, N, N, ink, PX_ROUND + 7);
    pxBox(x + 1, y + 1, N - 2, N - 2, 7 - ink, PX_ROUND + 6);
    if (on)
        pxBox(x + 3, y + 3, N - 6, N - 6, ink, PX_ROUND + 4);
}

void pxStarFace(float cx, float cy, uint8_t ink)
{
    const PxSprite s = ink ? SP_MATHS_HEAD_STAR_DARK : SP_MATHS_HEAD_STAR;
    pxSprite(s, fl(cx - pxSpriteWidth(s) / 2.0f + .5f), fl(cy - pxSpriteHeight(s) / 2.0f + .5f));
}

void pxSmallHead(CharacterId who, float cx, float cy, uint8_t ink)
{
    const PxSprite s = who == CHAR_MOA ? SP_MATHS_HEAD_MOA : SP_MATHS_HEAD_DAD;
    const int x = fl(cx - pxSpriteWidth(s) / 2.0f + .5f), y = fl(cy - pxSpriteHeight(s) / 2.0f + .5f);
    if (ink)
    {
        pxSprite(s, x - 1, y, 7, 7), pxSprite(s, x + 1, y, 7, 7);
        pxSprite(s, x, y - 1, 7, 7), pxSprite(s, x, y + 1, 7, 7);
    }
    pxSprite(s, x, y);
}

void pxBar(int x, int y, int w, int h, float fraction, uint8_t ink)
{
    pxBox(x, y, w, h, ink, 2);
    pxBox(x + 1, y + 1, w - 2, h - 2, 7 - ink, 1);
    fraction = fraction < 0 ? 0 : fraction > 1 ? 1 : fraction;
    pxRect(x + 2, y + 2, (int)((w - 4) * fraction), h - 4, ink);
}

void pxDots(int at, int count)
{
    for (int i = 0; i < count; i++)
    {
        int x = 187 - (count - i) * 6 - 1;
        pxBox(x, 6, 6, 6, pxInk(), 1);
        if (i >= at)
            pxRect(x + 1, 7, 4, 4, 7 - pxInk());
    }
}

void pxTabs(int selected)
{
    const int X = 10, Y = 159, W = 180, H = 31, SEG = 58, PITCH = 59;
    static const struct { PxIcon icon; Str label; } TABS[] = {
        {IC_BELL, S_TABS_ALARM}, {IC_STOPWATCH, S_TABS_STOPWATCH}, {IC_TIMER, S_TABS_TIMER}};
    const uint8_t ink = pxPlain ? pxInk() : 7, paper = 7 - ink; // plain: a white bar with a black piece
    pxBox(X, Y, W, H, pxPlain ? ink : 0, 4);
    if (pxPlain)
        pxBox(X + 1, Y + 1, W - 2, H - 2, paper, 3);
    else
        pxRect(X + 4, Y + H - 1, W - 8, 1, 7);
    for (int i = 1; i < 3; i++)
        if (selected != i - 1 && selected != i)
            pxRect(X + 2 + i * PITCH - 1, Y + 8, 1, H - 16, pxPlain ? ink : 3);
    for (int i = 0; i < 3; i++)
    {
        int x = X + 2 + i * PITCH, h = H - 4;
        uint8_t on = ink; // the icon and the name
        if (i != selected)
            pxTarget(T_TAB_0 + i, x, Y + 2, SEG, h, false);
        if (i == selected && !pxPlain) // the light day plate, at night too
        {
            pxBox(x, Y + 2, SEG, h, 4, 2);
            pxBox(x, Y + 2, SEG - 1, h - 1, 7, 2);
            pxBox(x + 1, Y + 3, SEG - 2, h - 2, 6, 1);
            on = paper;
        }
        else if (i == selected || pxPressed == T_TAB_0 + i)
            pxBox(x, Y + 2, SEG, h, ink, 2), on = paper;
        pxIcon(TABS[i].icon, x + SEG / 2.0f, Y + 12, on);
        pxText(PX_SMALL, tr(TABS[i].label), x + SEG / 2.0f, Y + 26, on, PX_CENTER);
    }
}

void pxArea(int x, int y, int w, int h, uint8_t id, bool stays, bool repeats)
{
    pxTarget(id, x, y, w, h, repeats);
    if (stays)
        staysIds[id / 8] |= 1 << (id % 8);
}

// ---- Screens ---------------------------------------------------------------------------------

void pxClear()
{
    memset(staysIds, 0, sizeof(staysIds));
}

PxMiddle pxArrowBox(int y, int h, int arrows, const PxColumn *columns, int count)
{
    const int X = 10, W = 180;
    pxPanel(X, y, W, h);
    int bottom = y + h - 1 - arrows; // the first row of the lower arrows
    PxMiddle middle = {y + 2 + arrows, h - 4 - 2 * arrows};
    pxRect(X + 1, middle.y - 1, W - 2, 1, pxLine());
    pxRect(X + 1, bottom - 1, W - 2, 1, pxLine());
    for (int i = 0, x = X + 1; i < count; x += columns[i++].width + 1)
    {
        const PxColumn &c = columns[i];
        if (i)
            pxRect(x - 1, y + 1, 1, bottom + arrows - y - 1, pxLine());
        for (int down = 0; down < 2; down++)
        {
            uint8_t id = down ? c.down : c.up;
            int top = down ? bottom : y + 1;
            bool pressed = id == pxPressed;
            pxArea(x, top, c.width, arrows, id, true, true);
            if (pressed) // all of it, up to the lines; only the box's own corners are cut
                pxBoxPart(X + 1, y + 1, W - 2, h - 2, pxInk(), 2, x, top, c.width, arrows);
            pxIcon(down ? IC_DOWN_SMALL : IC_UP_SMALL, c.middle, top + arrows / 2.0f, pressed ? 7 - pxInk() : pxInk());
        }
    }
    return middle;
}

// Black turns white and white black, as on a button that's pressed.
static void invert(int x, int y, int w, int h, int cut)
{
    for (int j = 0; j < h; j++)
        for (int k = max(cornerStart(cut, j), cornerStart(cut, h - 1 - j)), i = k; i < w - k; i++)
        {
            uint8_t &c = pxCanvas[(y + j) * PX_N + x + i];
            c = 7 - c;
        }
}

int pxTimeSetter(int y, int arrows, int frame, int left, int right, const char *leftName, const char *rightName)
{
    // The colon between them belongs to neither when one is pressed.
    static const struct
    {
        int x, w, shownX, shownW;
        float middle;
        uint8_t up, down;
    } HALVES[] = {{10, 90, 12, 81, 54.5f, T_HOUR_UP, T_HOUR_DOWN}, {100, 90, 107, 81, 145.5f, T_MIN_UP, T_MIN_DOWN}};
    const int h = 2 * arrows + frame + 4, digits = y + arrows + 2 + (leftName ? pxPlain ? 1 : 0 : (frame - 52) / 2);
    const int half = digits + 27; // the middle of the number: above it is up, below it is down
    pxPanel(10, y, 180, h);
    pxBigDigits(":", digits, 3, 100);
    const int over = digits + 6, under = digits + 50; // a line between them, with room for the colon
    pxRect(99, y + 1, 1, over - y - 1, pxLine());
    pxRect(99, under, 1, y + h - 1 - under, pxLine());
    for (int i = 0; i < 2; i++)
    {
        const auto &c = HALVES[i];
        const int n = i ? right : left;
        const char text[] = {(char)('0' + n / 10), (char)('0' + n % 10), 0};
        pxBigDigits(text, digits, 3, c.middle);
        if (leftName)
            pxText(PX_SMALL, i ? rightName : leftName, c.middle, y + arrows + 56, pxInk(), PX_CENTER);
        pxIcon(IC_UP, c.middle, y + 2 + arrows / 2.0f, pxInk());
        pxIcon(IC_DOWN, c.middle, y + h - 2 - arrows / 2.0f, pxInk());
        pxArea(c.x, y, c.w, half - y, c.up, true, true); // (held, it goes on)
        pxArea(c.x, half, c.w, y + h - half, c.down, true, true);
        if (pxPressed == c.up)
            invert(c.shownX, y + 2, c.shownW, half - y - 2, 2);
        else if (pxPressed == c.down)
            invert(c.shownX, half, c.shownW, y + h - 3 - half, 2);
    }
    return y + h + 2;
}

static void cornerButton(bool close, uint8_t id)
{
    pxIconButton(10, 10, 26, 26, close ? IC_CLOSE : IC_BACK, id, PX_LIGHT);
}

void pxBackButton(bool close)
{
    cornerButton(close, T_BACK);
}

void pxHeader(const char *title, uint8_t backId, bool close)
{
    cornerButton(close, backId);
    pxTitle(PX_TITLE, title, 43, 30);
}
