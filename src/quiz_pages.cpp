#include "quiz_pages.h"

#include "app.h"
#include "memory_pages.h"
#include "screens.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static uint8_t paper() { return 7 - pxInk(); }

static void place(PxSprite s, float cx, float cy, uint8_t ink = 0)
{
    pxSprite(s, (int)floorf(cx - pxSpriteWidth(s) / 2.0f + .5f), (int)floorf(cy - pxSpriteHeight(s) / 2.0f + .5f), ink, 7 - ink);
}

// Å, ä and so on, which need room above them.
static bool hasDots(const char *letter)
{
    const uint8_t second = (uint8_t)letter[0] == 0xC3 ? (uint8_t)letter[1] & 0xDF : 0; // (as a capital)
    return second == 0x85 || second == 0x84 || second == 0x96;
}

static void drawPlayer(QuizPlayer who, float cx, float cy, uint8_t ink)
{
    if (who == PLAYS_STAR)
        pxStarFace(cx, cy, ink);
    else if (who == PLAYS_MOM)
        pxSmallHead(CHAR_MOA, cx, cy, ink);
    else if (who == PLAYS_CAT)
        place(ink ? SP_RITA_STAMP_CAT_ON : SP_RITA_STAMP_CAT, cx, cy);
}

// y: the middle of the face.
static void drawDad(QuizLook look, int y)
{
    static const PxSprite FACE[] = {SP_MEMORY_TALK_DAD_HAPPY, SP_MEMORY_TALK_DAD_THINKING, SP_QUIZ_DAD_NEUTRAL,
                                    SP_MEMORY_TALK_DAD_SHOCKED, SP_MEMORY_TALK_DAD_EXCITED, SP_QUIZ_DAD_SURPRISED,
                                    SP_MEMORY_TALK_DAD_LAUGH, SP_MEMORY_TALK_DAD_SUSPICIOUS};
    const PxSprite s = FACE[look];
    pxSprite(s, 165 - pxSpriteWidth(s) / 2, y - pxSpriteHeight(s) / 2);
}

// Its lines in the middle of (cx, cy), `step` apart.
static int linesOf(const char *text)
{
    int n = 1;
    for (; *text; text++)
        n += *text == '\n';
    return n;
}

static void drawLines(const char *text, float cx, float cy, int step)
{
    const int count = linesOf(text);
    for (int i = 0; i < count; i++)
    {
        char line[48];
        const size_t length = strcspn(text, "\n");
        snprintf(line, sizeof(line), "%.*s", (int)length, text);
        pxTextMid(PX_LABEL, line, cx, cy + (i - (count - 1) / 2.0f) * step, pxInk());
        text += length + (text[length] == '\n');
    }
}

// ---- L8b: who plays, and how hard ----------------------------------------------------------------

static void drawLevels(QuizLevel chosen)
{
    static const int Y = 162, W = 60, MIDDLE = 176;
    pxSprite(SP_QUIZ_LEVEL_TRACK, 10, Y);
    pxSprite(SP_QUIZ_LEVEL_CHOSEN, 12 + chosen * W, Y + 2);
    for (int i = 0; i < QUIZ_LEVELS; i++)
    {
        const char *name = tr((Str)(S_QUIZ_LEVEL_1 + i));
        pxTextMid(PX_LABEL, name, 40 + i * W, MIDDLE + hasDots(name + 1), i == chosen ? 0 : 7);
        if (i && i != chosen && i - 1 != chosen)
            pxRect(10 + i * W, Y + 8, 1, 12, 7);
        pxArea(10 + i * W, Y, W, 28, T_SPOT_0 + SPOT_QUIZ_LEVEL + i, true);
    }
}

void pageQuizStart(QuizLevel level, int record)
{
    char best[40];
    snprintf(best, sizeof(best), tr(record ? S_QUIZ_ALONE_BEST : S_QUIZ_ALONE_FIRST), record);
    const char *const TEXT[QUIZ_WAYS][2] = {
        {tr(S_MEMORY_ALONE), best}, {tr(S_QUIZ_MOM), tr(S_QUIZ_MOM_IS)}, {tr(S_QUIZ_TWO), tr(S_QUIZ_TWO_IS)}};
    pxHeader(tr(S_QUIZ_WHO), T_BACK, true);
    for (int i = 0; i < QUIZ_WAYS; i++)
    {
        const int y = 39 + i * 41, H = 40;
        const PxFace f = pxButton(10, y, 180, H, PX_LIGHT, T_SPOT_0 + i);
        const float middle = pxMid(y, H, f.d);
        if (i == QUIZ_TWO)
            pxStarFace(25, middle - 4, f.ink), drawPlayer(PLAYS_CAT, 47, middle + 5, f.ink);
        else if (f.ink) // (the larger ones are for white)
            drawPlayer(i ? PLAYS_MOM : PLAYS_STAR, 37, middle, f.ink);
        else
            place(i ? SP_QUIZ_CHOOSE_MOM : SP_QUIZ_CHOOSE_STAR, 37, middle);
        pxText(PX_TITLE, TEXT[i][0], 66, y + 19 + f.d, f.ink);
        pxText(PX_LABEL, TEXT[i][1], 66, y + 35 + f.d, f.ink);
    }
    drawLevels(level);
}

// ---- L8c, L8j, L8l, L8u, L8v: the board ----------------------------------------------------------

int quizBoxX(int place) { return 11 + place % QUIZ_CATEGORIES * 45; }

int quizBoxY(int place) { return 94 + place / QUIZ_CATEGORIES * 32; }

void pageQuizBoard(const QuizBoardPage &p)
{
    static const struct { PxIcon icon; Str name; } EVERYDAY[QUIZ_TOPICS] = {
        {IC_BUG, S_QUIZ_ANIMALS}, {IC_GLOBE, S_QUIZ_WORLD}, {IC_NOTE, S_QUIZ_MUSIC}, {IC_MOON, S_QUIZ_SPACE},
        {IC_HEART, S_QUIZ_BODY}, {IC_APPLE, S_QUIZ_FOOD}, {IC_BOOK, S_QUIZ_STORIES}, {IC_CASTLE, S_QUIZ_HISTORY},
    }, HARD[QUIZ_TOPICS] = {
        {IC_FILM, S_QUIZ_MOVIES}, {IC_BUG, S_QUIZ_ANIMALS}, {IC_GLOBE, S_QUIZ_WORLD}, {IC_NOTE, S_QUIZ_MUSIC},
        {IC_MOON, S_QUIZ_SPACE}, {IC_APPLE, S_QUIZ_FOOD}, {IC_FLASK, S_QUIZ_SCIENCE}, {IC_CASTLE, S_QUIZ_HISTORY},
    };
    const bool alone = p.other == PLAYS_NOBODY;
    const Str SAYS[] = {alone ? S_QUIZ_PICK : p.other == PLAYS_MOM ? S_QUIZ_PICK_HER : S_QUIZ_PICK_STAR, S_QUIZ_PICK_MOM,
                        S_QUIZ_PICK_CAT};
    pxBackButton();
    drawDad(LOOKS_HAPPY, 38);
    pxTalk(10, 40, 124, 22, 7);
    pxTextMid(PX_LABEL, tr(SAYS[p.turn]), 72, 51, pxInk());
    drawPlayer(PLAYS_STAR, 56, 24, memoryScoreBox(43, p.turn == PLAYS_STAR, p.stars[0]));
    if (!alone)
        drawPlayer(p.other, 104, 24, memoryScoreBox(91, p.turn != PLAYS_STAR, p.stars[1]));
    pxSprite(SP_QUIZ_BOARD, 10, 66, pxInk(), paper());
    for (int i = 0; i < QUIZ_CATEGORIES; i++)
    {
        const auto &topic = (p.level == QUIZ_HARD ? HARD : EVERYDAY)[p.topic[i]];
        pxIcon(topic.icon, quizBoxX(i) + 21.5f, 76, pxInk());
        pxText(PX_SMALL, tr(topic.name), quizBoxX(i) + QUIZ_BOX_W / 2, 91, pxInk(), PX_CENTER);
    }
    for (int i = 0; i < QUIZ_PLACES; i++)
    {
        const int boxX = quizBoxX(i), boxY = quizBoxY(i), boxW = i % QUIZ_CATEGORIES < 3 ? QUIZ_BOX_W : QUIZ_BOX_W - 1;
        if (p.place[i] != NOT_PLAYED)
        {
            drawPlayer((QuizPlayer)p.place[i], boxX + 22, boxY + 15.5f, pxInk()); // (nobody: an empty box)
            continue;
        }
        const int x = boxX + 2, y = boxY + 2, w = boxW - 4, h = QUIZ_BOX_H - 4;
        const uint8_t id = T_SPOT_0 + i;
        const PxFace f = p.taps ? pxButton(x, y, w, h, PX_DARK, id) : pxKey(x, y, w, h, i == p.pressed, PX_DARK);
        if (p.taps)
            pxArea(boxX, boxY, boxW, QUIZ_BOX_H, id, false);
        const int n = quizStars(p.level, i), step = 12;
        const float middle = pxMid(y, h, f.d), first = x + w / 2.0f - (n - 1) * step / 2.0f;
        for (int k = 0; k < n; k++)
            place(SP_QUIZ_STAR_11, first + k * step, middle, 7 - f.ink);
    }
}

// ---- The questions -------------------------------------------------------------------------------

// What dad says, beside his face.
static void drawTop(const char *line, QuizLook look)
{
    const int MIDDLE = 66; // of the bubble and the face
    pxBackButton();
    drawDad(look, MIDDLE);
    const bool high = linesOf(line) > 2;
    const int h = high ? 48 : 42;
    pxTalk(10, MIDDLE - h / 2, 122, h, h / 2 - 2);
    drawLines(line, 71, MIDDLE, high ? 12 : 13);
}

static const char *answerText(const QuizText &t, int answer) { return answer ? t.wrong[answer - 1] : t.right; }

static PxFont fontFor(const char *text) { return pxTextWidth(PX_TITLE, text) > 142 ? PX_LABEL : PX_TITLE; }

static PxFont fontFor(const QuizText &t) // the same for all three
{
    for (int i = 0; i < QUIZ_ANSWERS; i++)
        if (fontFor(answerText(t, i)) == PX_LABEL)
            return PX_LABEL;
    return PX_TITLE;
}

static void drawAnswer(PxFont font, const char *text, int x, float middle, uint8_t ink)
{
    pxTextMid(font, text, x, middle + (font == PX_TITLE && hasDots(text) ? 2 : 0), ink, PX_LEFT);
}

// The black end of an answer's box, with its letter. h: of the whole box, as for pxKey().
static void drawTab(int y, int h, int w, const PxFace &f)
{
    pxBox(11, y + 1 + f.d, w, h - 4, f.ink, 2);
    pxRect(9 + w, y + 1 + f.d, 2, h - 4, f.ink); // straight on the inside
}

// They're always the same, so that they give nothing away; those that have sounded are black.
static void drawNotes(int x, int y, int played)
{
    static const uint8_t HEAD[QUIZ_NOTES] = {16, 16, 12, 12, 10, 10, 12};
    for (int i = 0; i < QUIZ_NOTES; i++)
    {
        const int left = x + 4 + i * 19, at = y + HEAD[i], stem = at - y > 14 ? at - 14 : y;
        pxRect(left + 11, stem, 1, at + 4 - stem, pxInk());
        pxBox(left, at, 12, 8, pxInk(), 3);
        if (i >= played)
            pxBox(left + 1, at + 1, 10, 6, paper(), 2);
    }
}

static void drawPictures(const QuizAskPage &p)
{
    static const int Y = 104, W = 58, H = 82;
    for (int i = 0; i < QUIZ_ANSWERS; i++)
    {
        const int x = 10 + i * 61;
        const PxSprite picture = p.question->picture[p.order[i]];
        if (i == p.wrong)
        {
            pxDotted(x, Y, W, H);
            pxSprite(picture, x + 7, Y + 18);
            pxIcon(IC_CLOSE, x + 29, Y + 62, pxInk());
            continue;
        }
        const PxFace f = p.taps ? pxButton(x, Y, W, H, PX_LIGHT, T_SPOT_0 + i)
                                : pxKey(x, Y, W, H, false, i == p.chosen ? PX_CHOSEN : PX_LIGHT);
        if (f.ink) // a white line around it
            pxBox(x + 6, Y + 17 + f.d, pxSpriteWidth(picture) + 2, pxSpriteHeight(picture) + 2, f.ink, 1);
        pxSprite(picture, x + 7, Y + 18 + f.d);
        const char letter[] = {(char)('A' + i), 0};
        if (i == p.chosen)
            drawPlayer(p.who, x + 29, Y + 62 + f.d, f.ink);
        else
            pxTextMid(PX_LABEL, letter, x + 29, Y + 62 + f.d, f.ink);
    }
}

void pageQuizAsk(const QuizAskPage &p)
{
    const QuizText &t = p.question->text[language];
    drawTop(p.line ? p.line : t.question, p.look);
    if (p.question->pictures)
    {
        drawPictures(p);
        return;
    }
    static const uint8_t ROW[2][QUIZ_ANSWERS] = {{100, 130, 161}, {121, 144, 167}};
    const bool tune = t.tune >= 0;
    const int h = tune ? 22 : 29, TAB = 26, letterX = 11 + TAB / 2, textX = tune ? 41 : 44;
    const PxFont font = tune ? PX_LABEL : fontFor(t);
    if (tune)
    {
        pxIconButton(10, 92, 28, 26, IC_PLAY, T_SPOT_0 + SPOT_QUIZ_PLAY, PX_DARK, true);
        drawNotes(46, 92, p.notes);
    }
    for (int i = 0; i < QUIZ_ANSWERS; i++)
    {
        const int y = ROW[tune][i];
        const char *text = answerText(t, p.order[i]);
        if (i == p.wrong)
        {
            const float middle = y + h / 2.0f - .5f;
            pxDotted(10, y, 180, h);
            for (int k = 2; k < h; k += 3)
                pxRect(10 + TAB, y + k, 1, 1, pxInk());
            pxIcon(IC_CLOSE, letterX, middle, pxInk());
            drawAnswer(font, text, textX, middle, pxInk());
            continue;
        }
        const PxFace f = p.taps ? pxButton(10, y, 180, h, PX_LIGHT, T_SPOT_0 + i)
                                : pxKey(10, y, 180, h, false, i == p.chosen ? PX_CHOSEN : PX_LIGHT);
        const float middle = pxMid(y, h, f.d);
        const char letter[] = {(char)('A' + i), 0};
        drawTab(y, h, TAB, f);
        pxTextMid(PX_LABEL, letter, letterX, middle, 7 - f.ink);
        drawAnswer(font, text, textX, middle, f.ink);
        if (i == p.chosen)
            drawPlayer(p.who, 176, middle, f.ink);
    }
}

// ---- L8e, L8k, L8o, L8x: the right answer --------------------------------------------------------

void pageQuizAnswer(const QuizAnswerPage &p)
{
    static const PxSprite FACE[] = {SP_QUIZ_DAD_LARGE_HAPPY, SP_QUIZ_DAD_LARGE_HAPPY, SP_QUIZ_DAD_LARGE_HAPPY,
                                    SP_QUIZ_DAD_LARGE_SHOCKED, SP_QUIZ_DAD_LARGE_EXCITED, SP_QUIZ_DAD_LARGE_SURPRISED,
                                    SP_QUIZ_DAD_LARGE_LAUGH, SP_QUIZ_DAD_LARGE_SUSPICIOUS}; // (he never thinks here)
    const QuizText &t = p.question->text[language];
    const bool one = linesOf(t.learn) == 1;
    const PxSprite dad = FACE[p.look];
    pxHeader(p.title, T_BACK);
    drawPlayer(p.who, 176, 23, pxInk());
    pxSprite(one ? SP_QUIZ_BUBBLE_FACT_1_LINE : SP_QUIZ_BUBBLE_FACT_2_LINES, 10, 40, pxInk(), paper());
    const PxFont font = pxTextWidth(PX_TITLE, t.right) > 150 ? PX_LABEL : PX_TITLE;
    const int tick = pxIconWidth(IC_CHECK), room = 180 - tick - 7 - pxTextWidth(font, t.right); // as pxGroup() does it
    const int x = 10 + room / 2, before = tick + 7 + room % 2;
    pxIcon(IC_CHECK, x + tick / 2.0f, 55 + (font == PX_TITLE && hasDots(t.right) ? 2 : 0), pxInk());
    drawAnswer(font, t.right, x + before, 55, pxInk());
    drawLines(t.learn, 100, one ? 76 : 81, 13);
    pxSprite(dad, 120 - pxSpriteWidth(dad) / 2, 164 - pxSpriteHeight(dad));
    const PxFace f = pxButton(10, 162, 180, 28, PX_DARK, T_SPOT_0);
    pxTextMid(PX_TITLE, tr(S_GAMES_GO_ON), 100, pxMid(162, 28, f.d), f.ink);
}
