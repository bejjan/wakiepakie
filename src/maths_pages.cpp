#include "maths_pages.h"

#include "app.h"
#include "cheer.h"
#include "level_map.h"
#include "strings.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static uint8_t paper() { return 7 - pxInk(); }
static uint8_t spot(int n) { return T_SPOT_0 + n; }

// ---- Pictures by their middle -------------------------------------------------------------------

// Some were drawn with empty edges, which count when they're placed: w x h, with the picture at (x, y).
struct Edges
{
    uint8_t w, h, x, y;
};
static const Edges NO_EDGES = {}, POINT_STAR = {13, 13, 1, 1}, CROSS = {30, 30, 4, 3};

static void place(PxSprite s, float cx, float cy, uint8_t black = 0, uint8_t white = 7, const Edges &e = NO_EDGES)
{
    const int w = e.w ? e.w : pxSpriteWidth(s), h = e.h ? e.h : pxSpriteHeight(s);
    const int x = (int)floorf(cx - w / 2.0f + .5f) + e.x, y = (int)floorf(cy - h / 2.0f + .5f) + e.y;
    pxSprite(s, x, y, black, white);
}

static void drawPointStar(float cx, float cy)
{
    place(SP_MATHS_POINT_STAR, cx, cy, pxInk(), 7, POINT_STAR);
}

// A player's little face, on something where ink is what's drawn with.
static void drawFace(MathsPlayer who, float cx, float cy, uint8_t ink, bool crown = false)
{
    // On the star's uppermost point. #: ink, o: what it's on
    static const char *const CROWN[] = {"#....#....#", "##..#o#..##", "#o##ooo##o#", "#ooooooooo#", "###########"};
    if (who == PLAYER_STAR)
    {
        pxStarFace(cx, cy, ink);
        const int x = (int)floorf(cx + .5f) - 5, y = (int)floorf(cy + .5f) - 9;
        for (int k = 0; k < 5 && crown; k++)
            for (int i = 0; i < 11; i++)
                if (CROWN[k][i] != '.')
                    pxRect(x + i, y + k, 1, 1, CROWN[k][i] == '#' ? ink : 7 - ink);
    }
    else
        pxSmallHead(who == PLAYER_DAD ? CHAR_DAD : CHAR_MOA, cx, cy, ink);
}

// ---- Parts --------------------------------------------------------------------------------------

static void drawPanel(int x, int y, int w, int h)
{
    pxBox(x, y, w, h, pxInk(), 3);
    pxBox(x + 2, y + 2, w - 4, h - 4, paper(), 2);
}

static void drawBar(int x, int y, int w, int h, float fraction)
{
    fraction = fraction < 0 ? 0 : fraction > 1 ? 1 : fraction;
    pxBox(x, y, w, h, pxInk(), 2);
    pxBox(x + 2, y + 2, w - 4, h - 4, paper(), 1);
    pxRect(x + 3, y + 3, lrintf((w - 6) * fraction), h - 6, pxInk());
}

static void drawPoints(int points)
{
    char text[12];
    snprintf(text, sizeof(text), "%d", points);
    pxText(PX_TITLE, text, 190, 30, pxInk(), PX_RIGHT);
    drawPointStar(190 - pxTextWidth(PX_TITLE, text) - 10, 23);
}

static void drawButton(int x, int w, int y, int h, const char *text)
{
    PxFace f = pxButton(x, y, w, h, PX_DARK, T_SPOT_0);
    pxGroup(x, x + w, pxMid(y, h, f.d), -1, PX_TITLE, text, f.ink, 6);
}

static void drawGoOn(Str text = S_GAMES_GO_ON) // back to the levels
{
    drawButton(10, 180, 162, 28, tr(text));
}

static void drawShout(const char *text)
{
    const bool marks = strchr(text, '\xC3') != nullptr; // on the capitals: they need more room
    const int y = marks ? 6 : 8, h = marks ? 34 : 30;
    pxBurst(150, h, y);
    pxText(PX_TITLE, text, 100, y + 2 + (h - 15) / 2 + 15, pxInk(), PX_CENTER);
}

// White on black: that wasn't it.
static void drawAlmost(float cx, float cy, PxFont f)
{
    const char *text = tr(S_MATHS_ALMOST);
    const int w = pxTextWidth(f, text) + (f == PX_TITLE ? 14 : 8), h = f == PX_TITLE ? 23 : 18;
    pxBox((int)lrintf(cx - w / 2.0f), (int)lrintf(cy - h / 2.0f), w, h, pxInk(), 3);
    pxTextMid(f, text, cx, cy, paper());
}

static void drawCross(int cx, int cy, uint8_t ink)
{
    pxSprite(SP_MATHS_CROSS, cx - 11, cy - 11, 0, ink);
}

static void drawAnswers(const MathsAnswers &a, int y, int w, int h, int columns, int x0 = 10, int step = 46)
{
    char text[MATHS_OPTIONS][4];
    bool fits = true; // all four have the same size
    for (int i = 0; i < MATHS_OPTIONS; i++)
    {
        snprintf(text[i], sizeof(text[i]), "%d", a.question->options[i]);
        fits = fits && pxTextWidth(PX_TITLE, text[i]) * 2 <= w - 6;
    }
    for (int i = 0; i < MATHS_OPTIONS; i++)
    {
        const int x = x0 + i % columns * step, top = y + i / columns * (h + 4);
        if (i == a.wrong)
        {
            pxBox(x, top, w, h, pxInk(), 3);
            drawCross(x + w / 2, top + h / 2, paper());
            continue;
        }
        if (a.tried >> i & 1)
        {
            drawCross(x + w / 2, top + h / 2, pxInk());
            continue;
        }
        PxFace f = pxButton(x, top, w, h, i == a.lit ? PX_CHOSEN : PX_LIGHT, a.lit < 0 ? spot(i) : 0, true);
        pxTextLarge(fits ? PX_TITLE : PX_LABEL, text[i], x + w / 2.0f, pxMid(top, h, f.d) - .5f, 2, f.ink);
    }
}

// solved: with its answer, for her to see after a wrong one.
static void drawSum(const MathsQuestion &q, float cy, bool solved = false)
{
    char text[24];
    mathsText(q, solved, solved, text, sizeof(text));
    const PxFont f = pxTextWidth(PX_TITLE, text) * 2 <= 176 ? PX_TITLE : PX_LABEL;
    pxTextLarge(f, text, 100, cy, 2, pxInk());
}

// ---- L6: "Välj spel" ----------------------------------------------------------------------------

static const struct { Str name, about; } GAMES[WAYS] = {
    {S_MATHS_PRACTICE, S_MATHS_PRACTICE_IS}, {S_MATHS_BLITZ, S_MATHS_BLITZ_IS}, {S_MATHS_DUEL, S_MATHS_DUEL_IS}};

void pageMathsStart(const int cups[WAYS])
{
    pxHeader(tr(S_MATHS_PICK), T_BACK, true);
    if (cups[0] + cups[1] + cups[2] == WAYS * MATHS_LEVELS)
    {
        drawFace(PLAYER_STAR, 176, 25, pxInk(), true);
        pxArea(160, 10, 32, 29, spot(SPOT_CROWN), true);
    }
    for (int i = 0; i < WAYS; i++)
    {
        const int y = 40 + i * 51, H = 48;
        const PxFace f = pxButton(10, y, 180, H, PX_LIGHT, spot(i));
        const float middle = pxMid(y, H, f.d);
        if (i == WAY_PRACTICE)
            for (int k = 0; k < 3; k++)
                pxTextLarge(PX_TITLE, (const char *[]){"1", "+", "2"}[k], 20 + k * 11, middle, 1, f.ink);
        else if (i == WAY_BLITZ)
            pxSprite(SP_MATHS_BOLT, 21, (int)middle - pxSpriteHeight(SP_MATHS_BOLT) / 2, f.ink);
        else // with a white edge between them
            pxSmallHead(CHAR_MOA, 40, middle + 3, 7), pxSmallHead(CHAR_DAD, 24, middle - 3, 7);
        const char *name = tr(GAMES[i].name);
        const bool dots = (uint8_t)name[0] == 0xC3; // on the capital: they need more room
        pxText(PX_TITLE, name, 55, y + (dots ? 26 : 24) + f.d, f.ink);
        pxText(PX_LABEL, tr(GAMES[i].about), 55, y + 38 + f.d, f.ink);
        char text[8];
        snprintf(text, sizeof(text), "%d/%d", cups[i], MATHS_LEVELS);
        pxText(PX_LABEL, text, 182, y + 19 + f.d, f.ink, PX_RIGHT);
        place(cups[i] ? SP_MATHS_CUP_14 : SP_MATHS_CUP_14_EMPTY, 182 - pxTextWidth(PX_LABEL, text) - 11, y + 14 + f.d, f.ink, 7 - f.ink);
    }
}

// ---- L6b to L6i: "Öva" --------------------------------------------------------------------------

enum Mark : uint8_t
{
    MARK_NONE,
    MARK_TAKEN, // crossed out
    MARK_EMPTY, // only its place
};

// n garments, the last ones marked, in one or two rows in the middle of the space from x0.
static void drawPile(int garment, int n, float x0, float width, int columns = 0, int step = 26, int marked = 0,
                     Mark mark = MARK_NONE)
{
    static const PxSprite GARMENTS[] = {SP_MATHS_GARMENT_MOSSA, SP_MATHS_GARMENT_TSHIRT, SP_MATHS_GARMENT_STOVLAR};
    if (!columns)
        columns = n > 4 ? 3 : n > 1 ? 2 : 1;
    const int rows = (n + columns - 1) / columns;
    for (int i = 0; i < n; i++)
    {
        const float x = x0 + width / 2 - columns * step / 2.0f + step / 2.0f + i % columns * step;
        const float y = 78 - rows * 15 + 15 + i / columns * 30;
        const Mark m = i >= n - marked ? mark : MARK_NONE;
        if (m == MARK_EMPTY)
        {
            place(SP_MATHS_EMPTY_PLACE, x, y, pxInk());
            continue;
        }
        place(GARMENTS[garment], x, y);
        if (m == MARK_TAKEN)
            place(SP_MATHS_TAKEN_CROSS, x, y, pxInk(), paper(), CROSS);
    }
}

static void drawPictures(const MathsQuestion &q)
{
    switch (q.sum)
    {
    case SUM_COUNT: drawPile(q.garment, q.a, 10, 180, q.a > 8 ? 5 : 4, 28); break;
    case SUM_PLUS:
        drawPile(q.garment, q.a, 16, 76);
        drawPile(q.garment, q.b, 108, 76);
        pxTextLarge(PX_TITLE, "+", 100, 78, 2, pxInk());
        break;
    case SUM_MINUS: drawPile(q.garment, q.a, 10, 180, 5, 26, q.b, MARK_TAKEN); break;
    case SUM_TEN: drawPile(q.garment, 10, 10, 180, 5, 30, q.b, MARK_EMPTY); break;
    default: // groups, side by side
        for (int i = 0, w = 172 / q.a; i < q.a; i++)
        {
            drawPile(q.garment, q.b, 14 + i * w, w, 2);
            if (i)
                pxRect(14 + i * w - 1, 50, 2, 56, pxInk());
        }
        break;
    }
}

void pageMathsPractice(const MathsPracticePage &p)
{
    const MathsQuestion &q = *p.answers.question;
    const uint8_t ink = pxInk();
    pxBackButton();
    drawPoints(p.points);
    for (int i = 0; i < MATHS_QUESTIONS; i++) // how far she is; small: that one took more than one try
    {
        const int x = 44 + i * 9, y = 20;
        if (i < p.count && !p.done[i])
        {
            pxRect(x + 2, y + 2, 3, 3, ink);
            continue;
        }
        pxBox(x, y, 7, 7, ink, 2);
        if (i >= p.count)
            pxRect(x + 2, y + 2, 3, 3, paper());
    }
    drawPanel(10, 42, 180, 72);

    char text[24] = "", plus[8];
    if (!q.pictures)
        drawSum(q, 78);
    else if (q.sum == SUM_COUNT)
        snprintf(text, sizeof(text), "%s", tr(S_MATHS_HOW_MANY));
    else
        mathsText(q, true, p.answers.lit >= 0, text, sizeof(text));
    if (q.pictures)
        drawPictures(q);

    const bool gained = p.answers.lit >= 0 && p.gained, almost = p.answers.lit < 0 && p.answers.tried;
    if (almost && q.sum == SUM_COUNT) // (no room for both)
        *text = 0;
    if (*text)
        pxTextLarge(PX_TITLE, text, gained || almost ? 76 : 100, 131, 1, ink);
    if (gained)
    {
        snprintf(plus, sizeof(plus), "+%d", p.gained);
        pxTextLarge(PX_TITLE, plus, *text ? 151 : 92, 131, 1, ink);
        drawPointStar(*text ? 181 : 122, 131);
    }
    else if (almost)
        drawAlmost(*text ? 160 : 100, 131, *text ? PX_LABEL : PX_TITLE);
    drawAnswers(p.answers, 149, 42, 41, 4);
}

// ---- L6k to L6q: against the clock, and against us ----------------------------------------------

// Streaks that fly out from an empty middle, 2 * rx by 2 * ry, and get wider all the way to the frame.
// Another seed: others, so that they seem to move.
static void drawStreaks(int n, float rx, float ry, float wide, uint32_t dice)
{
    const int edge = 8, end = PX_N - edge; // inside the frame
    auto roll = [&dice](int k) { return (int)((dice = dice * 1103515245 + 12345) >> 16) % k; };
    for (int i = 0; i < n; i++)
    {
        const float angle = (i + roll(60) / 100.0f) * 2 * (float)M_PI / n, dx = cosf(angle), dy = sinf(angle);
        const float from = 1 / sqrtf(dx * dx / (rx * rx) + dy * dy / (ry * ry)) + roll(14);
        const float out = (PX_N / 2 - edge) / max(fabsf(dx), fabsf(dy)), most = wide * (6 + roll(5)) / 10;
        if (out - from < 8)
            continue;
        for (float r = from; r < out + most; r++)
        {
            const int w = max(1, (int)lrintf(most * (r - from) / (out - from)));
            const int x = lrintf(PX_N / 2 + dx * r - w / 2.0f), y = lrintf(PX_N / 2 + dy * r - w / 2.0f);
            const int x0 = max(x, edge), y0 = max(y, edge), x1 = min(x + w, end), y1 = min(y + w, end);
            if (x1 > x0 && y1 > y0)
                pxRect(x0, y0, x1 - x0, y1 - y0, pxInk());
        }
    }
}

void pageMathsReady(int picture)
{
    static const struct { Str word; uint8_t zoom, streaks, rx, ry, wide; } PICTURES[READY_PICTURES] = {
        {S_MATHS_READY, 1, 0, 0, 0, 0},     {S_MATHS_READY, 2, 16, 70, 60, 6},
        {S_MATHS_STEADY, 1, 20, 62, 50, 8}, {S_MATHS_STEADY, 2, 28, 82, 38, 10},
        {S_MATHS_GO, 3, 32, 62, 44, 12},    {S_MATHS_GO, 5, 32, 80, 56, 12},
    };
    const auto &p = PICTURES[picture];
    const char *text = tr(p.word);
    if (p.streaks)
        drawStreaks(p.streaks, p.rx, p.ry, p.wide, 7 + picture);
    if (p.word == S_MATHS_GO)
    {
        const int w = pxTextWidth(PX_TITLE, text) * p.zoom + 34, h = p.zoom * 20 + 24;
        pxBurst(w, h, 100 - h / 2 - 2, true);
        pxTextLarge(PX_TITLE, text, 100, 100, p.zoom, paper());
    }
    else
        pxTextLarge(PX_TITLE, text, 100, 100, p.zoom, pxInk());
    pxBackButton();
}

// The answers in "Blixt"
static const int BLITZ_TOP = 80, BLITZ_W = 88, BLITZ_H = 44, BLITZ_DX = 92, BLITZ_DY = 48;

// The right one under her finger there bursts into what it gave: larger for every step of the streak, and
// always around the middle of the button. The screen's edge may cut it off, but never the number.
static void drawHit(const MathsBlitzPage &p)
{
    const MathsBlitz &b = *p.score;
    const int times = max(b.times, 1);
    char text[8];
    snprintf(text, sizeof(text), "+%d", b.gained);
    const int x = 10 + p.answers.lit % 2 * BLITZ_DX, y = BLITZ_TOP + p.answers.lit / 2 * BLITZ_DY;
    const int middle = x + BLITZ_W / 2, cy = y + BLITZ_H / 2;
    const int wide = pxTextWidth(PX_TITLE, text), size = times >= 7 && !p.past && wide * 3 <= BLITZ_W + 4 ? 3 : 2;
    const int w = max(84 + times * 5, wide * size + 30), h = 58 + times * 3;
    pxRect(x, y, BLITZ_W, BLITZ_H, paper()); // the button is gone
    pxBurst(w, h, cy - h / 2 - 2, true, middle);
    pxTextLarge(PX_TITLE, text, constrain(middle, 8 + wide * size / 2, 192 - wide * size / 2), p.past ? cy - 9 : cy, size, paper());
    if (p.past)
        pxTextMid(PX_TITLE, tr(S_MATHS_PAST_RECORD), middle, cy + 16, paper(), PX_CENTER);
}

// How far her streak has got, as one bar with a part for each step. It ends in a flame, which it lights
// when it's full.
static void drawStreak(const MathsBlitz &b)
{
    const int x0 = 45, middle = 23, h = 16, round = 24, end = 190 - round; // the flame's holder
    const int parts = BLITZ_MOST - 1, full = max(b.times, 1) - 1, top = middle - h / 2 + 3;
    const uint8_t ink = pxInk();
    const bool lit = full == parts;
    pxBox(x0 - 3, middle - h / 2, end + 12 - x0, h, ink, 2);
    pxBox(x0 - 1, middle - h / 2 + 2, end + 9 - x0, h - 4, paper(), 1);
    auto from = [&](int i) { return x0 + (int)lrintf(i * (end + 2 - x0) / (float)parts); };
    for (int i = 0; i < parts; i++)
    {
        const int x = from(i), w = from(i + 1) - 1 - x;
        if (i)
            pxRect(x - 1, top + h - 8, 1, 3, ink); // where the next one begins
        if (i <= full)
            pxRect(x, top, i < full ? w : lrintf(w * mathsCharged(b)), h - 6, ink);
    }
    pxBox(end, middle - round / 2, round, round, ink, PX_ROUND + round / 2);
    if (!lit)
        pxBox(end + 2, middle - round / 2 + 2, round - 4, round - 4, paper(), PX_ROUND + round / 2 - 2);
    pxSprite(SP_MATHS_FLAME, end + round / 2 - 7, middle - 9, lit ? paper() : ink, lit ? ink : paper());
}

void pageMathsBlitz(const MathsBlitzPage &p)
{
    const MathsBlitz &b = *p.score;
    const bool wrong = p.answers.wrong >= 0, right = p.answers.lit >= 0 && !wrong;
    pxBackButton();
    drawStreak(b);
    drawSum(*p.answers.question, 57, wrong);
    drawAnswers(p.answers, BLITZ_TOP, BLITZ_W, BLITZ_H, 2, 10, BLITZ_DX);

    // Her points in the corner, and the time beside them: as long until they have five digits.
    const int low = 184;
    char text[12];
    snprintf(text, sizeof(text), "%d", b.points);
    pxTextMid(PX_TITLE, text, 190, low, pxInk(), PX_RIGHT);
    pxStarFace(176 - pxTextWidth(PX_TITLE, text), right ? low - 2 : low, pxInk()); // it hops
    drawBar(10, low - 6, b.points < 10000 ? 106 : 95, 12, p.left);
    if (right) // over all of it
        drawHit(p);
}

void pageMathsDuel(const MathsDuelPage &p)
{
    const uint8_t ink = pxInk();
    pxBackButton();
    if (p.answers.wrong >= 0)
        drawAlmost(114, 23, PX_TITLE);
    else
        pxText(PX_TITLE, tr(S_MATHS_FIRST_HOME), 114, 29, ink, PX_CENTER);
    drawPanel(10, 42, 180, 73);
    for (int i = 0; i < PLAYERS; i++)
    {
        const auto &l = p.lane[i];
        const int y = 54 + i * 23;
        const double at = 26 + l.right * 13.6;
        if (i)
            pxRect(14, y - 12, 160, 1, ink);
        for (int k = 1; k <= MATHS_QUESTIONS; k++) // the steps ahead
            if (26 + k * 13.6 - 9 > at + (l.stuck ? 24 : 4))
                pxRect((int)(26 + k * 13.6) - 1, y, 2, 2, ink);
        drawFace(l.who, at, y, ink, p.crown);
        if (l.stuck)
        {
            const char *um = tr(S_MATHS_UM);
            const bool room = at + 13 + pxTextWidth(PX_LABEL, um) < 174; // or behind, near the flag
            pxTextMid(PX_LABEL, um, (int)at + (room ? 13 : -13), y, ink, room ? PX_LEFT : PX_RIGHT);
        }
    }
    for (int y = 0; y < 69; y++) // the finish
        for (int x = 0; x < 12; x++)
            pxRect(176 + x, 44 + y, 1, 1, !x || (y / 4 + x / 4) % 2 == 0 ? ink : paper());
    drawSum(*p.answers.question, 134, p.answers.wrong >= 0);
    drawAnswers(p.answers, 153, 42, 37, 4);
}

// ---- L6j, L6n to L6r: how it went ---------------------------------------------------------------

static const PxSprite PODIUM_FACE[PLAYERS][3] = {
    {SP_MATHS_STAR_FACE_48, SP_MATHS_STAR_FACE_48, SP_MATHS_STAR_FACE_48},
    {SP_MATHS_PODIUM_DAD_1, SP_MATHS_PODIUM_DAD_2, SP_MATHS_PODIUM_DAD_3},
    {SP_MATHS_PODIUM_MOA_1, SP_MATHS_PODIUM_MOA_2, SP_MATHS_PODIUM_MOA_3},
};

void pageMathsResult(int right, int points, float fill, bool crown)
{
    char text[24];
    drawConfetti();
    snprintf(text, sizeof(text), tr(S_MATHS_RIGHT_OF), right);
    pxBurst(130, 30, 8);
    pxText(PX_TITLE, text, 100, 32, pxInk(), PX_CENTER);
    place(SP_MATHS_STAR_FACE_70, 100, crown ? 81 : 77);
    if (crown)
        place(SP_MEMORY_CROWN, 100, 50);
    snprintf(text, sizeof(text), "+%d", points);
    pxText(PX_TITLE, text, 92, 133, pxInk(), PX_CENTER);
    drawPointStar(92 + pxTextWidth(PX_TITLE, text) / 2.0f + 11, 126);
    drawBar(20, 140, 138, 14, fill); // to the cup
    place(fill >= 1 ? SP_MATHS_CUP_14 : SP_MATHS_CUP_14_EMPTY, 171, 147, pxInk(), paper());
    drawGoOn();
}

void pageMathsPodium(const MathsPodiumPage &p)
{
    static const struct { uint8_t x, h; } STEPS[PLAYERS] = {{70, 52}, {14, 36}, {128, 26}};
    drawConfetti();
    drawShout(p.shout);
    PxFont font = PX_TITLE; // the same for all three
    for (const auto &one : p.place)
        if (pxTextWidth(PX_TITLE, one.text) > 48)
            font = PX_LABEL;
    for (int i = 0; i < PLAYERS; i++)
    {
        const int x = STEPS[i].x, h = STEPS[i].h, y = 158 - h, middle = x + 29;
        const uint8_t ink = i ? pxInk() : paper();
        const MathsPlayer who = p.place[i].who;
        const char *text = p.place[i].text;
        pxBox(x, y, 58, h, pxInk(), 2);
        if (i)
            pxBox(x + 2, y + 2, 54, h - 4, paper(), 1);
        else
            pxTextLarge(PX_TITLE, "1", middle, y + 15, 1, ink);
        pxText(font, text, middle, y + h - (i == 2 ? 5 : 6) - (font == PX_LABEL ? 2 : 0), ink, PX_CENTER);
        const PxSprite face = PODIUM_FACE[who][i];
        place(face, middle, y - pxSpriteHeight(face) / 2.0f + (who != PLAYER_STAR));
        if (!i) // the winner's crown
            place(SP_GAME_HAT_KRONA, middle, y - pxSpriteHeight(face) - 1);
    }
    drawGoOn();
}

void pageMathsList(const MathsListPage &p)
{
    const int top = 57, high = 20;
    char text[40];
    drawShout(p.shout);
    snprintf(text, sizeof(text), tr(S_BLOCKS_LEVEL), p.level);
    int dots[MATHS_LIST][2]; // from the face to the score
    bool played = false; // or it's only to look at
    for (int i = 0; i < p.count; i++)
        played = played || p.row[i].now;
    pxTextMid(PX_LABEL, text, 100, 49, pxInk());
    for (int i = 0; i < p.count; i++)
    {
        const MathsRow &r = p.row[i];
        const int middle = top + i * high + high / 2;
        const uint8_t ink = r.now ? paper() : pxInk();
        if (r.now)
            pxBox(10, middle - 9, 180, 19, pxInk(), 3);
        if (r.place)
        {
            snprintf(text, sizeof(text), "%d", r.place);
            pxTextMid(PX_TITLE, text, 24, middle, ink);
        }
        const bool face = r.now || !played || r.who != PLAYER_STAR; // the star shows which of hers is this round
        if (face)
            drawFace(r.who, 50, middle, ink, p.crown);
        snprintf(text, sizeof(text), "%d", r.score);
        pxTextMid(PX_TITLE, text, 180, middle, ink, PX_RIGHT);
        dots[i][0] = face ? 66 : 38, dots[i][1] = 174 - pxTextWidth(PX_TITLE, text);
    }
    drawConfetti(true);
    for (int i = 0; i < p.count; i++) // (last: it may fall behind them)
        for (int x = dots[i][1]; x >= dots[i][0]; x -= 5)
            pxRect(x, top + i * high + high / 2 + 3, 2, 2, p.row[i].now ? paper() : pxInk());
    drawGoOn(S_GAMES_BACK);
}

// ---- L6s, L6t: the cups -------------------------------------------------------------------------

void pageMathsLevel(int cup, int next)
{
    const uint8_t ink = pxInk();
    char text[48];
    drawConfetti();
    snprintf(text, sizeof(text), tr(next ? S_MATHS_NEW_LEVEL : S_MATHS_A_CUP), next);
    pxBurst(130, 36, 7);
    pxText(PX_TITLE, text, 100, 34, ink, PX_CENTER);
    place(SP_MATHS_CUP_66, 100, 89, ink, paper());
    snprintf(text, sizeof(text), "%d", cup);
    pxTextLarge(PX_TITLE, text, 100, 71, 1, paper());
    static const Edges BIG = {19, 19, 1, 1}, SMALLER = {19, 19, 4, 4};
    place(SP_MATHS_BIG_STAR, 40, 70, ink, 7, BIG), place(SP_MATHS_BIG_STAR, 160, 70, ink, 7, BIG);
    place(SP_MATHS_BIG_STAR_SMALL, 26, 102, ink, 7, SMALLER), place(SP_MATHS_BIG_STAR_SMALL, 174, 102, ink, 7, SMALLER);
    if (next)
    {
        snprintf(text, sizeof(text), tr(S_MATHS_NEW_IS), tr((Str)(S_MATHS_LEVEL_1 + next - 1)));
        const PxFont f = pxTextWidth(PX_TITLE, text) <= 172 ? PX_TITLE : PX_LABEL;
        const int w = pxTextWidth(f, text) + 6;
        pxRect(100 - w / 2, 125, w, 24, paper());
        pxText(f, text, 100, 143, ink, PX_CENTER);
    }
    drawButton(10, 180, 158, 32, tr(S_GAMES_GO_ON));
}

void pageMathsAllTen(MathsWay way)
{
    drawConfetti();
    place(SP_MATHS_CUP_BIG, 100, 100);
    place(SP_MATHS_STAR_FACE_48, 100, 73);
    drawShout(tr(S_MATHS_ALL_TEN));
    place(SP_HEAD_DAD_EXCITED, 38, 122), place(SP_HEAD_MOA_EXCITED, 162, 123);
    const char *name = tr(GAMES[way].name); // on the foot
    pxTextMid(pxTextWidth(PX_TITLE, name) > 44 ? PX_LABEL : PX_TITLE, name, 100, 141, paper());
    drawGoOn();
}

void pageMathsCrown()
{
    drawConfetti();
    drawShout(tr(S_MATHS_ALL));
    place(SP_MATHS_STAR_FACE_70, 100, 100);
    place(SP_GAME_HAT_KRONA, 100, 58);
    place(SP_MEMORY_TALK_DAD_LAUGH, 33, 112), place(SP_MEMORY_TALK_MOA_EXCITED, 167, 112);
    const char *text = tr(S_MATHS_CROWNED);
    const int w = pxTextWidth(PX_TITLE, text) + 6;
    pxRect(100 - w / 2, 137, w, 20, paper()); // no confetti behind it
    pxText(PX_TITLE, text, 100, 154, pxInk(), PX_CENTER);
    drawGoOn();
}

void pageMathsMap(const MathsScores &s, MathsWay way, int at)
{
    LevelMap m = {tr(GAMES[way].name), mathsCups(s, way), 1, MATHS_LEVELS, at - 1, true, 0, false, false,
                  tr((Str)(S_MATHS_LEVEL_1 + at - 1)), way == WAY_BLITZ, {}};
    for (int i = 0; i < MATHS_LEVELS; i++)
        m.node[i] = {i < s.open[way], mathsHas(s, i + 1, way), 0};
    pageMap(m);
}
