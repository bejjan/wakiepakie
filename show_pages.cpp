#include "show_pages.h"

#include "app.h"

#include <stdio.h>
#include <string.h>

// ---- Text on one line or two -----------------------------------------------------------------

struct Lines
{
    char text[2][64];
    int count, width; // of the wider one
};

// Two if one is wider than room: split at the space that makes the longer line shortest, or at the first.
static Lines split(PxFont f, const char *text, int room, bool atFirst = false)
{
    Lines l;
    snprintf(l.text[0], sizeof(l.text[0]), "%s", text);
    l.count = 1, l.width = pxTextWidth(f, text);
    if (l.width <= room)
        return l;
    int best = 999;
    for (const char *space = strchr(text, ' '); space; space = strchr(space + 1, ' '))
    {
        char a[64];
        snprintf(a, sizeof(a), "%.*s", (int)(space - text), text);
        int w = max(pxTextWidth(f, a), pxTextWidth(f, space + 1));
        if (w >= best)
            continue;
        best = w;
        l.count = 2, l.width = w;
        snprintf(l.text[0], sizeof(l.text[0]), "%s", a);
        snprintf(l.text[1], sizeof(l.text[1]), "%s", space + 1);
        if (atFirst)
            break;
    }
    return l;
}

static bool dotted(const char *s) // capitals that are taller than the others
{
    return strstr(s, "Å") || strstr(s, "Ä") || strstr(s, "Ö");
}

// ---- The show ----------------------------------------------------------------------------------

static void blank(uint8_t gray)
{
    pxRect(0, 0, PX_N, PX_N, gray);
}

// A shout at the bottom: a burst as wide as its text.
static void yell(const char *text, bool dark = false)
{
    const int WIDEST = 188, NARROWEST = 120, AROUND = 24;
    Lines l = split(PX_TITLE, text, WIDEST - AROUND);
    int w = min(WIDEST, max(NARROWEST, l.width + 30));
    int h = l.count == 1 ? 31 : 50, pitch = 18, top = 2; // the first line's place
    if (l.count == 1 && dotted(l.text[0]))
        h += 4, top += 2;
    else if (l.count == 2 && dotted(l.text[1]))
        h += 3, pitch += 3;
    int y = (l.count == 1 ? 191 : 197) - h;
    pxBurst(w, h, y, dark);
    int baseline = y + top + (h - pitch * l.count + 3) / 2 + 15;
    for (int i = 0; i < l.count; i++)
        pxText(PX_TITLE, l.text[i], 100, baseline + i * pitch, dark ? 7 : 0, PX_CENTER);
}

// Quiet talk: a bubble as wide as its text, its bottom edge on the row bottom, its left edge at x
// (or in the middle: x < 0). The tail goes up from tailX, 12 cells, tipDx to the side.
static void talk(const char *text, int x, int bottom, int room, int tailX, int tipDx, int extra)
{
    Lines l = split(PX_LABEL, text, room);
    int w = l.width + 18, h = 14 * l.count + 13 + extra, y = bottom - h;
    if (x < 0)
        x = (PX_N - w) / 2;
    pxBubble(x, y, w, h, tailX, tailX + tipDx, y - 12);
    for (int i = 0; i < l.count; i++)
        pxText(PX_LABEL, l.text[i], x + w / 2.0f, y + (h - 14 * l.count + 4) / 2 + 10 + i * 14, 0, PX_CENTER);
}

void pagePsst(uint8_t character, const char *text, int down)
{
    blank(7);
    pxSpriteInPlace(character ? SP_SHOW_WAVE_MOA : SP_SHOW_WAVE_DAD, down);
    pxSpriteInPlace(character ? SP_SHOW_HAND_MOA : SP_SHOW_HAND_DAD, down);
    talk(text, -1, 185, 172, 76, 2, 3);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

void pageShout(uint8_t character, const char *text)
{
    blank(7);
    pxSpriteInPlace(character ? SP_SHOW_LAUGH_MOA : SP_SHOW_LAUGH_DAD);
    yell(text);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

void pageShoutDark(uint8_t character, const char *text)
{
    blank(0);
    pxSpriteInPlace(character ? SP_SHOW_SHOCKED_MOA : SP_SHOW_SHOCKED_DAD, 0, 7, 0);
    yell(text, true);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

// Surprised, screaming, dizzy, while the alarm clock in the corner falls to bits.
void pageShaken(uint8_t character, const char *text, int step, int side)
{
    static const PxSprite FACES[2][3][2] = {
        {{SP_SHAKE_SHAKEN_DAD_1_LEFT, SP_SHAKE_SHAKEN_DAD_1_RIGHT},
         {SP_SHAKE_SHAKEN_DAD_2_LEFT, SP_SHAKE_SHAKEN_DAD_2_RIGHT},
         {SP_SHAKE_SHAKEN_DAD_3_LEFT, SP_SHAKE_SHAKEN_DAD_3_RIGHT}},
        {{SP_SHAKE_SHAKEN_MOA_1_LEFT, SP_SHAKE_SHAKEN_MOA_1_RIGHT},
         {SP_SHAKE_SHAKEN_MOA_2_LEFT, SP_SHAKE_SHAKEN_MOA_2_RIGHT},
         {SP_SHAKE_SHAKEN_MOA_3_LEFT, SP_SHAKE_SHAKEN_MOA_3_RIGHT}},
    };
    static const PxSprite LINES[3][2] = {{SP_SHAKE_SWING_LINES_1_LEFT, SP_SHAKE_SWING_LINES_1_RIGHT},
                                         {SP_SHAKE_SWING_LINES_2_LEFT, SP_SHAKE_SWING_LINES_2_RIGHT},
                                         {SP_SHAKE_SWING_LINES_MOA_3_LEFT, SP_SHAKE_SWING_LINES_MOA_3_RIGHT}};
    static const PxSprite STARS[2][2] = {{SP_SHAKE_DIZZY_STARS_DAD_LEFT, SP_SHAKE_DIZZY_STARS_DAD_RIGHT},
                                         {SP_SHAKE_DIZZY_STARS_MOA_LEFT, SP_SHAKE_DIZZY_STARS_MOA_RIGHT}};
    static const PxSprite CLOCKS[] = {SP_SHAKE_ALARM_CLOCK_1, SP_SHAKE_ALARM_CLOCK_2, SP_SHAKE_ALARM_CLOCK_3,
                                      SP_SHAKE_ALARM_CLOCK_4, SP_SHAKE_ALARM_CLOCK_5, SP_SHAKE_ALARM_CLOCK_6};
    const int MIDDLE = 128; // of the burst: the clock is to the left of it
    const int face = (step - 1) / 2, who = character ? 1 : 0, right = side > 0;
    const bool dizzy = face == 2;

    blank(7);
    if (!dizzy || who)
        pxSpriteInPlace(LINES[face][right]);
    pxSpriteInPlace(FACES[who][face][right]);
    if (dizzy)
        pxSpriteInPlace(STARS[who][right]);
    if (dizzy && !who)
        pxSpriteInPlace(right ? SP_SHAKE_FLYING_GLASSES_RIGHT : SP_SHAKE_FLYING_GLASSES_LEFT);
    pxSpriteInPlace(CLOCKS[step - 1]);
    pxBurst(134, 33, 162, false, MIDDLE);
    pxText(PX_TITLE, text, MIDDLE, 188, 0, PX_CENTER);
}

static void snoozeButton(const char *first, const char *second)
{
    const int X = 6, Y = 6, H = 36, GAP = 8;
    int zz = pxTextWidth(PX_TITLE, "Zz"), w = max(pxTextWidth(PX_LABEL, first), pxTextWidth(PX_LABEL, second));
    PxFace f = pxButton(X, Y, zz + w + 3 * GAP, H, PX_LIGHT, T_SHOW_SNOOZE);
    float mid = pxMid(Y, H, f.d);
    pxTextMid(PX_TITLE, "Zz", X + GAP, mid, f.ink, PX_LEFT);
    pxText(PX_LABEL, first, X + 2 * GAP + zz, (int)mid - 2, f.ink);
    pxText(PX_LABEL, second, X + 2 * GAP + zz, (int)mid + 12, f.ink);
}

void pageHighFive(uint8_t character, const HighFivePage &p)
{
    blank(7);
    int up = p.up ? 5 : 0, ringY = (character ? 69 : 67) - up;
    pxSprite(p.hit ? SP_SHOW_STAR : SP_SHOW_RING, 99, ringY); // first: never over the face
    pxTarget(T_SHOW_RING, 99, ringY, 100, 100, false);
    pxSprite(character ? SP_SHOW_WAVE_MOA : SP_SHOW_WAVE_DAD, character ? 0 : 2, character ? 32 : 26);
    pxSprite(character ? SP_SHOW_HAND_MOA : SP_SHOW_HAND_DAD, character ? 118 : 122, (character ? 76 : 72) - up);
    if (p.snooze)
        snoozeButton(p.snooze, p.snooze2);
    yell(p.text);
}

void pageSnooze(uint8_t character, const char *text, int secondsLeft)
{
    blank(7);
    pxSpriteInPlace(character ? SP_SHOW_SLEEPING_MOA : SP_SHOW_SLEEPING_DAD);
    talk(text, 8, 189, 98, 80, 8, 0);
    PxFace f = pxPanel(124, 152, 70, 34, PX_DARK);
    char left[8];
    snprintf(left, sizeof(left), "%d:%02d", secondsLeft / 60, secondsLeft % 60);
    pxGroup(124, 194, pxMid(152, 34, 0, true), IC_BELL, PX_TITLE, left, f.ink, 5);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

static void ownName()
{
    pxName(TITLE_WAKIE, 22, 9);
    pxName(TITLE_PAKIE, 51, 42);
}

void pageGift(const char *start, int at, bool held)
{
    ownName();
    pxSpriteInPlace(SP_GIFT_SLEEPING_MOA);
    pxSpriteInPlace(SP_GIFT_SLEEPING_DAD);
    const int X = GIFT_TRACK_X, Y = GIFT_TRACK_Y, W = 180, H = 39;
    PxFace track = pxPanel(X, Y, W, H, PX_DARK);
    pxTextMid(PX_LABEL, start, X + 2 + GIFT_BELL + GIFT_WAY / 2.0f, pxMid(Y, H, 0, true), track.ink);
    pxRect(X + 2, Y + 2, at, H - 4, 0); // the bell wipes the text away
    PxFace f = pxKey(X + 2 + at, Y + 2, GIFT_BELL, H - 4, held, PX_CHOSEN);
    pxGroup(X + 2 + at, X + 2 + at + GIFT_BELL, pxMid(Y + 2, H - 4, f.d), IC_BELL, PX_TITLE, ">", f.ink, 5);
}

void pageGiftAwake(const char *text)
{
    ownName();
    pxSpriteInPlace(SP_GIFT_LAUGH_MOA);
    pxSpriteInPlace(SP_GIFT_LAUGH_DAD);
    pxBurst(172, 34, 151);
    pxText(PX_TITLE, text, 100, 177, 0, PX_CENTER);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

void pageUp(uint8_t character, const char *text)
{
    blank(7);
    pxSpriteInPlace(character ? SP_SETUP_DONE_MOA : SP_SETUP_DONE_DAD);
    pxSpriteInPlace(character ? SP_SETUP_FIST_LEFT_MOA : SP_SETUP_FIST_LEFT_DAD);
    pxSpriteInPlace(character ? SP_SETUP_FIST_RIGHT_MOA : SP_SETUP_FIST_RIGHT_DAD);
    pxBurst(172, 36, 154);
    pxText(PX_TITLE, text, 100, 181, 0, PX_CENTER);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

// ---- In the clock's scenery -----------------------------------------------------------------------

void pageConfirm(uint8_t character, const char *text)
{
    pxSpriteInPlace(character ? SP_SHOW_COOL_MOA : SP_SHOW_COOL_DAD);
    pxBurst(164, 46, 142);
    Lines l = split(PX_TITLE, text, 0, true); // the time, and the rest below it
    for (int i = 0; i < l.count; i++)
        pxText(PX_TITLE, l.text[i], 100, 165 + i * 18, 0, PX_CENTER);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

void pageTooEarly(uint8_t character, const char *const *lines, int count)
{
    pxSprite(character ? SP_BIG_MOA_TIRED : SP_BIG_DAD_TIRED, 8, 86);
    int h = 14 * count + 7, y = 75 - h;
    pxBubble(68, y, 120, h, 86, 70, 89);
    for (int i = 0; i < count; i++)
        pxText(PX_LABEL, lines[i], 128, y + 15 + i * 14 + (i > 1), 0, PX_CENTER);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}
