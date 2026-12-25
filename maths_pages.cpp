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

static void place(PxSprite s, float cx, float cy, uint8_t black = 0, uint8_t white = 7, const Edges &e = NO_EDGES,
                  bool rim = false)
{
    const int w = e.w ? e.w : pxSpriteWidth(s), h = e.h ? e.h : pxSpriteHeight(s);
    const int x = (int)floorf(cx - w / 2.0f + .5f) + e.x, y = (int)floorf(cy - h / 2.0f + .5f) + e.y;
    if (rim) // a white outline, as it's on black
    {
        pxSprite(s, x - 1, y, 7, 7), pxSprite(s, x + 1, y, 7, 7);
        pxSprite(s, x, y - 1, 7, 7), pxSprite(s, x, y + 1, 7, 7);
    }
    pxSprite(s, x, y, black, white);
}

static void drawPointStar(float cx, float cy)
{
    place(SP_MATHS_POINT_STAR, cx, cy, pxInk(), 7, POINT_STAR);
}

// A player's little face, on something where ink is what's drawn with.
static void drawFace(MathsPlayer who, float cx, float cy, uint8_t ink)
{
    static const PxSprite HEAD[PLAYERS] = {SP_MATHS_HEAD_STAR, SP_MATHS_HEAD_DAD, SP_MATHS_HEAD_MOA};
    place(HEAD[who], cx, cy, 0, 7, NO_EDGES, ink == 7 && who != PLAYER_STAR);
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

static void drawCloseAndAgain()
{
    pxIconButton(10, 162, 28, 28, IC_CLOSE, T_BACK, PX_LIGHT);
    drawButton(42, 148, 162, 28, tr(S_GAMES_AGAIN));
}

static void drawShout(const char *text)
{
    const bool marks = strchr(text, '\xC3') != nullptr; // on the capitals: they need more room
    const int y = marks ? 6 : 8, h = marks ? 34 : 30;
    pxBurst(150, h, y, pxNight);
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
            pxIconTwice(IC_CLOSE, x + w / 2, top + h / 2, paper(), false);
            continue;
        }
        if (a.tried >> i & 1)
        {
            pxIconTwice(IC_CLOSE, x + w / 2, top + h / 2, pxInk(), false);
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

// ---- L6 -----------------------------------------------------------------------------------------

void pageMathsStart(const MathsStartPage &p)
{
    const bool hers = p.player == PLAYER_STAR;
    char text[32];
    pxHeader(tr(S_APPS_MATHS), T_BACK);
    for (int i = 0; i < PLAYERS; i++)
    {
        const int x = 113 + i * 26;
        PxFace f = pxButton(x, 10, 25, 26, i == p.player ? PX_CHOSEN : PX_LIGHT, spot(SPOT_PLAYER + i), true);
        drawFace((MathsPlayer)i, x + 12.5f, pxMid(10, 26, f.d) - .5f, f.ink);
    }

    PxFace f = pxButton(10, 42, 180, 48, PX_LIGHT, spot(SPOT_LEVEL));
    snprintf(text, sizeof(text), tr(S_BLOCKS_LEVEL), p.level);
    pxText(PX_TITLE, text, 18, 60 + f.d, f.ink);
    pxText(PX_LABEL, tr((Str)(S_MATHS_LEVEL_1 + p.level - 1)), 18 + pxTextWidth(PX_TITLE, text) + 5, 59 + f.d, f.ink);
    place(p.cup ? SP_MATHS_CUP_22 : SP_MATHS_CUP_22_EMPTY, 174, 65 + f.d, f.ink);
    if (hers)
        drawBar(18, 68 + f.d, 138, 13, p.fill);
    else
    {
        snprintf(text, sizeof(text), tr(S_MATHS_RECORD_IS), p.record);
        pxText(PX_LABEL, text, 18, 80 + f.d, f.ink);
    }

    static const struct { PxIcon icon; Str name, more; } ROWS[WAYS] = {
        {IC_CHECK, S_MATHS_PRACTICE, S_MATHS_PRACTICE_IS},
        {IC_BOLT, S_MATHS_BLITZ, S_MATHS_BLITZ_IS},
        {IC_FLAG, S_MATHS_DUEL, S_MATHS_DUEL_US},
    };
    for (int i = 0; i < WAYS; i++)
    {
        const int y = 95 + i * 32, right = hers ? 164 : 183;
        PxFace f = pxButton(10, y, 180, 30, i == WAY_BLITZ ? PX_DARK : PX_LIGHT, spot(SPOT_WAY + i));
        const float middle = pxMid(y, 30, f.d);
        const char *name = tr(ROWS[i].name), *more = tr(i == WAY_DUEL && !hers ? S_MATHS_DUEL_THEM : ROWS[i].more);
        pxIcon(ROWS[i].icon, 26, middle, f.ink);
        pxTextMid(PX_TITLE, name, 42, middle, f.ink, PX_LEFT);
        if (hers)
        {
            const int top = (int)floorf(middle) - 6;
            if (p.stars >> i & 1)
                pxSprite(SP_MATHS_POINT_STAR, 171 + POINT_STAR.x, top + POINT_STAR.y, f.ink);
            else
                pxRect(171 + 5, top + 5, 3, 3, f.ink);
        }
        if (42 + pxTextWidth(PX_TITLE, name) + 6 + pxTextWidth(PX_LABEL, more) <= right)
            pxTextMid(PX_LABEL, more, right, middle + .5f, f.ink, PX_RIGHT);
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
        place(GARMENTS[garment], x, y, 0, 7, NO_EDGES, pxNight);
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
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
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

void pageMathsReady(int count, bool race)
{
    char text[8];
    snprintf(text, sizeof(text), "%d", count);
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
    pxText(PX_LABEL, tr(S_MATHS_READY), 114, 29, pxInk(), PX_CENTER);
    pxTextLarge(PX_TITLE, text, 100, race ? 98 : 112, race ? 6 : 7, pxInk());
    if (!race)
        return;
    pxTextMid(PX_LABEL, tr(S_MATHS_RACE_1), 100, 164, pxInk());
    pxTextMid(PX_LABEL, tr(S_MATHS_RACE_2), 100, 179, pxInk());
}

void pageMathsBlitz(const MathsBlitzPage &p)
{
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
    drawPoints(p.points);
    char text[12];
    snprintf(text, sizeof(text), "%d", p.points);
    drawBar(42, 16, min(92, 190 - pxTextWidth(PX_TITLE, text) - 10 - 9 - 42), 14, p.left); // up to the star
    drawSum(*p.answers.question, 82, p.answers.wrong >= 0);
    if (p.answers.wrong >= 0)
        drawAlmost(100, 50, PX_TITLE);
    if (p.times > 1) // several right in a row
    {
        snprintf(text, sizeof(text), "x%d", p.times);
        pxSprite(SP_MATHS_FLAME, 82, 42, pxInk(), paper());
        pxTextLarge(PX_TITLE, text, 82 + pxSpriteWidth(SP_MATHS_FLAME) + 3 + pxTextWidth(PX_TITLE, text) / 2.0f,
                    42 + pxSpriteHeight(SP_MATHS_FLAME) / 2, 1, pxInk());
    }
    drawAnswers(p.answers, 103, 88, 42, 2, 10, 92);
}

void pageMathsDuel(const MathsDuelPage &p)
{
    const uint8_t ink = pxInk();
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_DARK);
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
        drawFace(l.who, at, y, ink);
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
    {SP_MATHS_STAR_FACE_52, SP_MATHS_STAR_FACE_46, SP_MATHS_STAR_FACE_46},
    {SP_MATHS_PODIUM_DAD_1, SP_MATHS_PODIUM_DAD_2, SP_MATHS_PODIUM_DAD_3},
    {SP_MATHS_PODIUM_MOA_1, SP_MATHS_PODIUM_MOA_2, SP_MATHS_PODIUM_MOA_3},
};

void pageMathsResult(MathsPlayer who, int right, int points, float fill)
{
    char text[24];
    drawConfetti();
    snprintf(text, sizeof(text), tr(S_MATHS_RIGHT_OF), right);
    pxBurst(130, 30, 8, pxNight);
    pxText(PX_TITLE, text, 100, 32, pxInk(), PX_CENTER);
    place(who == PLAYER_STAR ? SP_MATHS_STAR_FACE_70 : PODIUM_FACE[who][0], 100, 77, 0, 7, NO_EDGES, pxNight);
    snprintf(text, sizeof(text), "+%d", points);
    pxText(PX_TITLE, text, 92, 133, pxInk(), PX_CENTER);
    drawPointStar(92 + pxTextWidth(PX_TITLE, text) / 2.0f + 11, 126);
    if (fill >= 0)
        drawBar(20, 140, 160, 14, fill);
    drawCloseAndAgain();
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
        place(face, middle, y - pxSpriteHeight(face) / 2.0f + (who != PLAYER_STAR), 0, 7, NO_EDGES, pxNight);
        if (!i) // the winner's crown
            place(SP_GAME_HAT_KRONA, middle, y - pxSpriteHeight(face) - 1, 0, 7, NO_EDGES, pxNight);
    }
    drawCloseAndAgain();
}

// ---- L6s, L6t: the cups -------------------------------------------------------------------------

void pageMathsLevel(int cup, int next)
{
    const uint8_t ink = pxInk();
    char text[48];
    drawConfetti();
    if (next)
        snprintf(text, sizeof(text), tr(S_MATHS_NEW_LEVEL), next);
    pxBurst(130, 36, 7, pxNight);
    pxText(PX_TITLE, next ? text : tr(S_MATHS_ALL_TEN), 100, 34, ink, PX_CENTER);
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
    drawButton(10, 180, 158, 32, tr(S_MATHS_GO_ON));
}

void pageMathsPrizes(const MathsScores &s)
{
    LevelMap m = {tr(S_MATHS_PRIZES), mathsTotal(s), 1, MATHS_LEVELS, s.chosen - 1, true, 6, false, false,
                  tr((Str)(S_MATHS_LEVEL_1 + s.chosen - 1)), {}};
    const int cups = mathsCups(s);
    for (int i = 0; i < MATHS_LEVELS; i++)
        m.node[i] = {i <= cups, i < cups, s.level[i].stars};
    pageMap(m);
}
