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

static const PxIcon TOPIC[QUIZ_TOPICS] = {IC_BUG, IC_GLOBE, IC_NOTE, IC_MOON, IC_HEART, IC_APPLE, IC_BOOK, IC_CASTLE};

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

// ---- L8b: who plays ------------------------------------------------------------------------------

void pageQuizStart(int record)
{
    char best[40];
    snprintf(best, sizeof(best), tr(record ? S_QUIZ_ALONE_BEST : S_QUIZ_ALONE_FIRST), record);
    const char *const TEXT[QUIZ_WAYS][2] = {
        {tr(S_MEMORY_ALONE), best}, {tr(S_QUIZ_MOM), tr(S_QUIZ_MOM_IS)}, {tr(S_QUIZ_TWO), tr(S_QUIZ_TWO_IS)}};
    pxHeader(tr(S_QUIZ_WHO), T_BACK, true);
    for (int i = 0; i < QUIZ_WAYS; i++)
    {
        const int y = 39 + i * 51, H = 49;
        const PxFace f = pxButton(10, y, 180, H, PX_LIGHT, T_SPOT_0 + i);
        const float middle = pxMid(y, H, f.d);
        if (i == QUIZ_TWO)
            pxStarFace(25, middle - 4, f.ink), drawPlayer(PLAYS_CAT, 47, middle + 6, f.ink);
        else if (f.ink) // (the larger ones are for white)
            drawPlayer(i ? PLAYS_MOM : PLAYS_STAR, 37, middle, f.ink);
        else
            place(i ? SP_QUIZ_CHOOSE_MOM : SP_QUIZ_CHOOSE_STAR, 37, middle);
        pxText(PX_TITLE, TEXT[i][0], 66, y + 24 + f.d, f.ink);
        pxText(PX_LABEL, TEXT[i][1], 66, y + 39 + f.d, f.ink);
    }
}

// ---- L8c, L8j, L8l: the board --------------------------------------------------------------------

int quizTileX(int place)
{
    static const uint8_t X[QUIZ_CATEGORIES] = {10, 55, 101, 146};
    return X[place % QUIZ_CATEGORIES];
}

int quizTileY(int place) { return 92 + place / QUIZ_CATEGORIES * 33; }

void pageQuizBoard(const QuizBoardPage &p)
{
    static const int W = QUIZ_TILE_W, H = QUIZ_TILE_H;
    const bool alone = p.other == PLAYS_NOBODY;
    const Str SAYS[] = {alone ? S_QUIZ_PICK : p.other == PLAYS_MOM ? S_QUIZ_PICK_HER : S_QUIZ_PICK_STAR, S_QUIZ_PICK_MOM,
                        S_QUIZ_PICK_CAT};
    pxBackButton();
    drawDad(LOOKS_HAPPY, 41);
    pxTalk(10, 40, 124, 22, 7);
    pxTextMid(PX_LABEL, tr(SAYS[p.turn]), 72, 51, pxInk());
    drawPlayer(PLAYS_STAR, 56, 24, memoryScoreBox(43, p.turn == PLAYS_STAR, p.stars[0]));
    if (!alone)
        drawPlayer(p.other, 104, 24, memoryScoreBox(91, p.turn != PLAYS_STAR, p.stars[1]));
    else if (p.record)
    {
        char text[8];
        snprintf(text, sizeof(text), "%d", p.record);
        pxText(PX_SMALL, tr(S_QUIZ_RECORD), 113, 21, pxInk(), PX_CENTER);
        pxTextMid(PX_LABEL, text, 113, 29, pxInk());
    }
    for (int i = 0; i < QUIZ_CATEGORIES; i++)
    {
        pxIcon(TOPIC[p.topic[i]], quizTileX(i) + W / 2, 73, pxInk());
        pxText(PX_SMALL, tr((Str)(S_QUIZ_ANIMALS + p.topic[i])), quizTileX(i) + W / 2, 89, pxInk(), PX_CENTER);
    }
    for (int i = 0; i < QUIZ_PLACES; i++)
    {
        const int x = quizTileX(i), y = quizTileY(i);
        if (p.place[i] != NOT_PLAYED)
        {
            pxDotted(x, y, W, H);
            drawPlayer((QuizPlayer)p.place[i], x + W / 2, y + H / 2.0f, pxInk());
            continue;
        }
        const PxFace f = p.taps ? pxButton(x, y, W, H, PX_DARK, T_SPOT_0 + i) : pxKey(x, y, W, H, i == p.pressed, PX_DARK);
        const int n = quizStars(i), left = (int)lrintf(x + W / 2 - (13 * n - 2) / 2.0f);
        const float middle = pxMid(y, H, f.d);
        for (int k = 0; k < n; k++)
            place(SP_QUIZ_STAR_11, left + 13 * k + 5.5f, middle, 7 - f.ink);
    }
}

// ---- The questions -------------------------------------------------------------------------------

// What dad says, beside his face. With the answer: who got it, if there are two.
static void drawTop(QuizPlayer who, const char *line, QuizLook look)
{
    const int MIDDLE = 66; // of the bubble and the face
    pxBackButton();
    drawPlayer(who, 54, 23, pxInk());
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
    const uint8_t second = (uint8_t)text[1];
    const bool dots = (uint8_t)text[0] == 0xC3 && (second == 0x85 || second == 0x84 || second == 0x96); // Å, Ä, Ö need room
    pxTextMid(font, text, x, middle + (font == PX_TITLE && dots ? 2 : 0), ink, PX_LEFT);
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
    drawTop(PLAYS_NOBODY, p.line ? p.line : t.question, p.look);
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

// ---- L8e, L8k, L8o: the right answer -------------------------------------------------------------

void pageQuizAnswer(const QuizAnswerPage &p)
{
    const QuizText &t = p.question->text[language];
    drawTop(p.who, p.line, p.look);
    pxBox(10, 94, 180, 28, pxInk(), 4);
    pxIcon(IC_CHECK, 27, 108, paper());
    drawAnswer(p.question->pictures || t.tune >= 0 ? fontFor(t.right) : fontFor(t), t.right, 44, 108, paper());
    pxBox(10, 125, 180, 34, pxInk(), 3);
    pxBox(12, 127, 176, 30, paper(), 2);
    drawLines(t.learn, 100, 142, 13);
    const PxFace f = pxButton(10, 162, 180, 28, PX_DARK, T_SPOT_0);
    pxTextMid(PX_TITLE, tr(S_GAMES_GO_ON), 100, pxMid(162, 28, f.d), f.ink);
}
