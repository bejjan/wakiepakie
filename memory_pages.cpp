#include "memory_pages.h"

#include "app.h"
#include "cheer.h"
#include "screens.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static uint8_t paper() { return 7 - pxInk(); }

// ---- The cards -----------------------------------------------------------------------------------

// The thick outline of the card that's pressed: in the gap around it and inside, not on its neighbours.
static void framePressed(int x, int y, int w, int h, uint8_t inside)
{
    pxFrame(x - 1, y - 1, w + 2, h + 2, 3, 1, 3, pxInk());
    pxFrame(x, y, w, h, 3, 4, 2, inside);
}

static void cardFromTheSide(int x, int y, int w, int h)
{
    pxBox(x + w / 2 - 5, y, 10, h, pxInk(), 2);
    pxRect(x + w / 2 - 1, y + 2, 4, h - 4, paper());
}

// Black with a picture on it, twice as large as elsewhere.
static void cardDown(int x, int y, int w, int h, int back, bool pressed)
{
    static const PxIcon ICON[] = {IC_SUN, IC_SNOW, IC_MOON, IC_NOTE, IC_LEAF, IC_BUG, IC_PRESENT};
    static const PxSprite STAMP[] = {SP_RITA_STAMP_CAT, SP_RITA_STAMP_HEART}; // from "Rita"
    const int ICONS = sizeof(ICON) / sizeof(*ICON);
    static_assert(ICONS + sizeof(STAMP) / sizeof(*STAMP) == MEMORY_BACKS, "one for each");
    PxFace f = pxKey(x, y, w, h, false, PX_DARK);
    if (back < ICONS)
        pxIconTwice(ICON[back], x + w / 2, y + (h - 3) / 2, f.ink);
    else
        pxSpriteTwice(STAMP[back - ICONS], x + w / 2, y + (h - 3) / 2, f.ink, 7 - f.ink);
    if (pressed)
        framePressed(x, y, w, h, f.ink);
}

static void cardUpEmpty(int x, int y, int w, int h)
{
    pxBox(x, y, w, h, pxInk(), 3);
    pxBox(x + 1, y + 1, w - 2, h - 2, 7, 2);
}

static void cardUp(int x, int y, int w, int h, PxSprite face)
{
    cardUpEmpty(x, y, w, h);
    pxSprite(face, x + w / 2 - pxSpriteWidth(face) / 2, y + (h + 1) / 2 - pxSpriteHeight(face) / 2);
}

static void frameHers(int x, int y, int w, int h)
{
    pxFrame(x + 1, y + 1, w - 2, h - 2, 2, 2, 2, 0);
}

// ---- L2s: the start ------------------------------------------------------------------------------

void pageMemoryStart(const MemoryScore *scores, int record)
{
    static const PxSprite FACE[RIVALS][2] = {{SP_MEMORY_TALK_DAD_LAUGH, SP_MEMORY_CHOOSE_DAD_PRESSED},
                                             {SP_MEMORY_TALK_MOA_HAPPY, SP_MEMORY_CHOOSE_MOA_PRESSED}};
    char text[24];
    pxHeader(tr(S_APPS_MEMORY), T_BACK, true);
    for (int i = 0; i < RIVALS; i++)
    {
        const int x = 10 + i * 91;
        const PxFace f = pxButton(x, 42, 89, 112, PX_LIGHT, T_SPOT_0 + i);
        const PxSprite face = FACE[i][f.ink != 0];
        pxSprite(face, x + 44 - pxSpriteWidth(face) / 2, 75 + f.d - pxSpriteHeight(face) / 2);
        pxTextMid(PX_TITLE, tr((Str)(S_MEMORY_RIVAL_DAD + i)), x + 44.5f, 111 + f.d, f.ink);
        pxTextMid(PX_LABEL, tr((Str)(S_MEMORY_DAD_IS + i)), x + 44.5f, 127 + f.d, f.ink);
        const int won = scores[i].won, STAR = 13; // the star with a cell around it
        snprintf(text, sizeof(text), "%d", won);
        const int width = STAR + (won ? 4 + pxTextWidth(PX_LABEL, text) : 0), left = lrintf(x + 44.5f - width / 2.0f);
        pxSprite(won ? SP_MATHS_POINT_STAR : SP_MEMORY_NO_WINS_YET, left + 1, 137 + f.d, f.ink, 7 - f.ink);
        if (won)
            pxTextMid(PX_LABEL, text, left + STAR + 4, 143 + f.d, f.ink, PX_LEFT);
    }
    const PxFace f = pxButton(10, 159, 180, 31, PX_LIGHT, T_SPOT_0 + SPOT_ALONE);
    const float middle = pxMid(159, 31, f.d);
    pxTextMid(PX_TITLE, tr(S_MEMORY_ALONE), 19, middle, f.ink, PX_LEFT);
    snprintf(text, sizeof(text), tr(record ? S_MEMORY_BEST : S_MEMORY_NO_BEST), record);
    pxTextMid(PX_LABEL, text, 183, middle + .5f, f.ink, PX_RIGHT);
}

// ---- L2: alone -----------------------------------------------------------------------------------

static const PxSprite MEMORY_FACE[MEMORY_FACES] = {
    SP_GAME_MEMORY_DAD_LAUGH,   SP_GAME_MEMORY_MOA_EXCITED, SP_GAME_MEMORY_DAD_SLEEPING, SP_GAME_MEMORY_MOA_SLEEPING,
    SP_GAME_MEMORY_DAD_SHOCKED, SP_GAME_MEMORY_MOA_LAUGH,   SP_GAME_MEMORY_DAD_EXCITED,  SP_GAME_MEMORY_MOA_SURPRISED};

void memoryCardPlace(int card, int *x, int *y, int *w, int *h)
{
    *x = 10 + card % 4 * 45 + (card % 4 > 1 ? 1 : 0), *y = 39 + card / 4 * 51;
    *w = 44, *h = 49;
}

void pageMemory(const MemoryPage &p)
{
    const bool pair = p.pair >= 0, cheer = pair && p.cheer;
    pxHeader(tr(cheer ? S_MEMORY_PAIR : S_APPS_MEMORY), T_BACK);
    char found[8];
    snprintf(found, sizeof(found), "%d/%d", p.found - (pair && !cheer), MEMORY_PAIRS);
    pxText(PX_LABEL, found, 188, 28, pxInk(), PX_RIGHT);
    for (int i = 0; i < MEMORY_CARDS; i++)
    {
        int x, y, W, H;
        memoryCardPlace(i, &x, &y, &W, &H);
        pxArea(x, y, W, H, T_SPOT_0 + i, true);
        if (i == p.turning)
        {
            cardFromTheSide(x, y, W, H);
            continue;
        }
        if (p.card[i] == CARD_DOWN)
        {
            cardDown(x, y, W, H, p.back, i == p.pressed);
            continue;
        }
        cardUp(x, y, W, H, MEMORY_FACE[p.face[i]]);
        const bool ofPair = pair && p.card[i] == CARD_FOUND && p.face[i] == p.pair;
        if (p.card[i] == CARD_CHOSEN || (ofPair && !cheer))
            frameHers(x, y, W, H);
        if (i == p.pressed)
            framePressed(x, y, W, H, 0);
        if (p.card[i] == CARD_FOUND && (cheer || !ofPair)) // ticked off, a new pair with a large one
        {
            const int size = ofPair ? 30 : 16, cx = x + W - 2 - size / 2, cy = y + H - 2 - size / 2;
            pxBox(cx - size / 2 - 1, cy - size / 2 - 1, size + 2, size + 2, 7, ofPair ? 9 : 6);
            pxBox(cx - size / 2, cy - size / 2, size, size, 0, ofPair ? 8 : 5);
            ofPair ? pxIconTwice(IC_CHECK, cx, cy, 7) : pxIcon(IC_CHECK, cx, cy, 7);
        }
    }
}

// ---- L2d to L2h: against one of them -------------------------------------------------------------

static const PxSprite LOOK[RIVALS][MEMORY_EVENTS] = {
    {SP_MEMORY_TALK_DAD_HAPPY, SP_MEMORY_TALK_DAD_SHOCKED, SP_MEMORY_TALK_DAD_LAUGH, SP_MEMORY_TALK_DAD_EXCITED,
     SP_MEMORY_TALK_DAD_THINKING, SP_MEMORY_TALK_DAD_LAUGH, SP_MEMORY_TALK_DAD_SUSPICIOUS},
    {SP_MEMORY_TALK_MOA_HAPPY, SP_MEMORY_TALK_MOA_SURPRISED, SP_MEMORY_TALK_MOA_HAPPY, SP_MEMORY_TALK_MOA_EXCITED,
     SP_MEMORY_TALK_MOA_THINKING, SP_MEMORY_TALK_MOA_EXCITED, SP_MEMORY_TALK_MOA_SURPRISED},
};

void memoryRivalCardPlace(int card, int *x, int *y, int *w, int *h)
{
    *x = 10 + card % 4 * 45 + (card % 4 > 1 ? 1 : 0), *y = 69 + card / 4 * 41;
    *w = 44, *h = 39;
}

// The same faces as alone, but closer: whole ones would be too small for the glasses and the mouths.
static void cardUpClose(int x, int y, int w, int h, PxSprite face, int edge)
{
    const int CHIN = 3; // that much below the picture
    cardUpEmpty(x, y, w, h);
    pxSpritePart(face, x + edge, y + edge, w - 2 * edge, h - 2 * edge, pxSpriteHeight(face) - CHIN - (h - 2 * edge));
}

static CharacterId headOf(MemoryRival who) { return who == RIVAL_DAD ? CHAR_DAD : CHAR_MOA; }

static void drawHead(bool hers, MemoryRival rival, float cx, float cy, uint8_t ink)
{
    hers ? pxStarFace(cx, cy, ink) : pxSmallHead(headOf(rival), cx, cy, ink);
}

// A bubble whose tail points right, from its row tail and eight down.
static void drawTalk(int x, int y, int w, int h, int tail)
{
    pxBox(x, y, w, h, pxInk(), 4);
    pxBox(x + 1, y + 1, w - 2, h - 2, paper(), 3);
    for (int r = 0; r < 9; r++)
    {
        const int end = w + 8 - r;
        pxRect(x + w - 1, y + tail + r, end - w + 1, 1, r ? paper() : pxInk());
        pxRect(x + end - 1, y + tail + r, 1, 1, pxInk());
    }
    pxRect(x + w - 1, y + tail, 1, 1, paper());
}

static void drawScore(const MemoryRivalPage &p, bool hers)
{
    const int x = hers ? 43 : 91;
    const bool on = p.herTurn == hers;
    const uint8_t ink = on ? paper() : pxInk();
    char text[4];
    pxBox(x, 11, 45, 26, pxInk(), 4);
    if (!on)
        pxBox(x + 1, 12, 43, 24, paper(), 3);
    drawHead(hers, p.rival, x + 13, 24, ink);
    snprintf(text, sizeof(text), "%d", p.pairs[!hers]);
    pxTextMid(PX_TITLE, text, x + 35, 24, ink);
}

void pageMemoryRival(const MemoryRivalPage &p)
{
    static const PxSprite MARK[RIVALS] = {SP_MEMORY_PAIR_DAD, SP_MEMORY_PAIR_MOA};
    pxIconButton(10, 10, 26, 26, IC_BACK, T_BACK, PX_LIGHT);
    drawScore(p, true);
    drawScore(p, false);
    drawTalk(10, 41, 124, 25, 9);
    pxTextMid(PX_LABEL, p.text, 72, 53.5f, pxInk());
    const PxSprite look = LOOK[p.rival][p.event];
    pxSprite(look, 166 - pxSpriteWidth(look) / 2, 38 - pxSpriteHeight(look) / 2);

    for (int i = 0; i < MEMORY_CARDS; i++)
    {
        int x, y, w, h;
        memoryRivalCardPlace(i, &x, &y, &w, &h);
        if (p.taps)
            pxArea(x, y, w, h, T_SPOT_0 + i, true);
        if (p.card[i] == CARD_HERS || p.card[i] == CARD_THEIRS) // a dotted place, and whose it is
        {
            for (int k = 0; k < w; k++)
                for (int j = 0; j < h; j += k && k < w - 1 ? h - 1 : 1)
                    if ((j + k) % 4 == 0)
                        pxRect(x + k, y + j, 1, 1, pxInk());
            drawHead(p.card[i] == CARD_HERS, p.rival, x + 22, y + 19.5f, pxInk());
        }
        else if (i == p.turning)
            cardFromTheSide(x, y, w, h);
        else if (p.card[i] == CARD_DOWN)
            cardDown(x, y, w, h, p.back, i == p.pressed);
        else
        {
            cardUpClose(x, y, w, h, MEMORY_FACE[p.face[i]], p.herCards ? 4 : 5); // (their frame is wider)
            p.herCards ? frameHers(x, y, w, h) : pxSprite(SP_MEMORY_FRAME_THEIRS, x, y);
            if (i == p.pressed)
                framePressed(x, y, w, h, 0);
            if (p.card[i] == CARD_FOUND)
            {
                const PxSprite mark = p.herCards ? SP_MEMORY_PAIR_STAR : MARK[p.rival];
                pxSprite(mark, x + w + 1 - pxSpriteWidth(mark), y + h + 1 - pxSpriteHeight(mark));
            }
        }
    }
}

// ---- L2i, L2j, L2k, L2m: how it went -------------------------------------------------------------

static const int FLOOR = 158;

static void drawStep(int x, int h, bool first, int pairs)
{
    char text[4];
    pxBox(x, FLOOR - h, 58, h, pxInk(), 2);
    if (!first)
        pxBox(x + 2, FLOOR - h + 2, 54, h - 4, paper(), 1);
    snprintf(text, sizeof(text), "%d", pairs);
    pxTextLarge(PX_TITLE, text, x + 29, FLOOR - h / 2.0f - .5f, 2, first ? paper() : pxInk());
}

static void drawOnStep(PxSprite s, int x, float cy)
{
    pxSprite(s, x + 29 - pxSpriteWidth(s) / 2, (int)floorf(cy - pxSpriteHeight(s) / 2.0f + .5f));
}

static void drawEnd(PxSprite who, int x, int h, int pairs, bool crown)
{
    const bool star = who == SP_MEMORY_END_STAR;
    const int DOWN = star ? 13 : 8; // how far the crown is pulled down over the hair, or the star's point
    drawStep(x, h, crown, pairs);
    drawOnStep(who, x, FLOOR - h - pxSpriteHeight(who) / 2.0f + !star);
    if (crown)
        drawOnStep(SP_MEMORY_CROWN, x, FLOOR - h - pxSpriteHeight(who) + DOWN - pxSpriteHeight(SP_MEMORY_CROWN) / 2.0f);
}

void pageMemoryEnd(MemoryRival rival, int hers, int theirs)
{
    static const PxSprite FACE[RIVALS][2] = {{SP_MEMORY_TALK_DAD_LAUGH, SP_MEMORY_TALK_DAD_SHOCKED},
                                             {SP_MEMORY_TALK_MOA_EXCITED, SP_MEMORY_TALK_MOA_SURPRISED}};
    const char *shout = tr(hers > theirs ? S_MEMORY_YOU_WON : hers == theirs ? S_MEMORY_DRAW : (Str)(S_MEMORY_DAD_WON + rival));
    drawConfetti();
    pxBurst(strlen(shout) > 10 ? 174 : 150, 30, 8);
    pxText(PX_TITLE, shout, 100, 32, pxInk(), PX_CENTER);
    if (hers == theirs)
    {
        drawEnd(SP_MEMORY_END_STAR, 41, 40, hers, true);
        drawEnd(FACE[rival][0], 101, 40, theirs, true);
    }
    else if (hers > theirs)
    {
        drawEnd(SP_MEMORY_END_STAR, 41, 52, hers, true);
        drawEnd(FACE[rival][1], 101, 38, theirs, false);
    }
    else
    {
        drawEnd(FACE[rival][0], 116, 52, theirs, true);
        drawEnd(SP_MEMORY_END_STAR, 56, 38, hers, false);
        const char *line[2]; // the winner's own comment, beside the crown
        int w = 0;
        for (int i = 0; i < 2; i++)
        {
            line[i] = tr((Str)(S_MEMORY_DAD_LINE_1 + rival * 2 + i));
            w = max(w, pxTextWidth(PX_LABEL, line[i]) + 13);
        }
        drawTalk(11, 41, w, 35, 13);
        for (int i = 0; i < 2; i++)
            pxTextMid(PX_LABEL, line[i], 11 + w / 2.0f, 52 + 13 * i, pxInk());
    }
    pxIconButton(10, 162, 28, 28, IC_CLOSE, T_BACK, PX_LIGHT);
    const PxFace f = pxButton(42, 162, 148, 28, PX_DARK, T_SPOT_0);
    pxGroup(42, 190, pxMid(162, 28, f.d), -1, PX_TITLE, tr(hers < theirs ? S_MEMORY_REMATCH : S_GAMES_AGAIN), f.ink, 6);
}
