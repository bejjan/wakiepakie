#include "setup_pages.h"

#include "app.h"

#include <string.h>

static void header(const char *title, PxSteps steps)
{
    pxHeader(title, T_BACK);
    pxDots(steps.at, steps.count);
}

static const char *upper(const char *text)
{
    static char out[64];
    return pxUpper(text, out, sizeof(out));
}

// ---- O1 - O2 --------------------------------------------------------------------------------

void pageHello(int character, PxSteps steps)
{
    static const struct
    {
        const char *hello, *name;
        PxSprite bubble;
        uint8_t id;
    } LANGUAGES[] = {{"Hej!", "Svenska", SP_SETUP_BUBBLE_LEFT, T_LANG_SV}, {"Hi!", "English", SP_SETUP_BUBBLE_RIGHT, T_LANG_EN}};
    pxDots(steps.at, steps.count);
    for (int i = 0; i < 2; i++)
    {
        const auto &l = LANGUAGES[i];
        int x = 10 + i * 91;
        bool pressed = pxPressed == l.id;
        pxArea(x, 23, 89, 61, l.id, false);
        pxSpriteInPlace(l.bubble, 0, 0, pressed ? 0 : 7); // pressed: all black
        pxText(PX_TITLE, l.hello, x + 44.5f, 46, pressed ? 7 : 0, PX_CENTER);
        pxText(PX_LABEL, l.name, x + 44.5f, 62, pressed ? 7 : 0, PX_CENTER);
    }
    pxSpriteInPlace(character ? SP_SETUP_HELLO_MOA : SP_SETUP_HELLO_DAD);
    pxSpriteInPlace(character ? SP_SETUP_HAND_RIGHT_MOA : SP_SETUP_HAND_RIGHT_DAD);
    pxSpriteInPlace(character ? SP_SETUP_HAND_LEFT_MOA : SP_SETUP_HAND_LEFT_DAD);
}

void pageAskWifi(int character, PxSteps steps)
{
    header(tr(S_TECH_WIFI), steps);
    pxSpriteInPlace(SP_SETUP_BUBBLE_WIFI);
    const Str LINES[] = {S_SETUP_WIFI_QUESTION, S_SETUP_WIFI_WHY_1, S_SETUP_WIFI_WHY_2};
    for (int i = 0; i < 3; i++)
        pxText(PX_LABEL, tr(LINES[i]), 100, 58 + i * 14, 0, PX_CENTER);
    pxSpriteInPlace(character ? SP_SETUP_THINKING_MOA : SP_SETUP_THINKING_DAD);
    const struct
    {
        Str text, small;
        PxTone tone;
        uint8_t id;
    } ANSWERS[] = {{S_SETUP_WIFI_YES, S_SETUP_WIFI_YES_SUB, PX_DARK, T_WIFI_CONNECT},
                   {S_SETUP_WIFI_NO, S_SETUP_WIFI_NO_SUB, PX_LIGHT, T_SETUP_SKIP}};
    for (int i = 0; i < 2; i++)
    {
        int y = 108 + i * 42;
        PxFace f = pxButton(98, y, 92, 40, ANSWERS[i].tone, ANSWERS[i].id);
        pxText(PX_LABEL, tr(ANSWERS[i].text), 144, y + 19 + f.d, f.ink, PX_CENTER);
        pxText(PX_SMALL, upper(tr(ANSWERS[i].small)), 144, y + 29 + f.d, f.ink, PX_CENTER);
    }
}

// ---- O3 - O5 --------------------------------------------------------------------------------

void pageWhere(const char *const *cities, int count, int chosen, PxSteps steps)
{
    header(tr(S_SETUP_WHERE), steps);
    for (int i = 0; i < count; i++)
        pxTextButton(10 + i % 2 * 91, 40 + i / 2 * 28, 89, 27, cities[i], T_CITY_0 + i, -1,
                     i == chosen ? PX_CHOSEN : PX_LIGHT, true);
    pxTextButton(10, 155, 180, 35, tr(S_SETUP_NEXT), T_SETUP_NEXT, IC_CHECK, PX_DARK);
}

void pageSetClock(const char value[5][8], PxSteps steps)
{
    header(tr(S_TECH_CLOCK), steps);
    clockColumns(39, 112, 26, value);
    pxTextButton(10, 153, 180, 37, tr(S_SETUP_NEXT), T_SETUP_NEXT, IC_CHECK, PX_DARK);
}

void pageFirstAlarm(int hour, int minute, bool on, PxSteps steps)
{
    header(tr(S_SETUP_ALARM), steps);
    int y = pxTimeSetter(39, 26, 56, hour, minute);
    PxFace f = pxButton(10, y, 89, 37, PX_LIGHT, T_ALARM_SWITCH, true);
    // The bell and the switch (38 wide), centred together.
    float m = pxMid(y, 37, f.d);
    int bell = pxIconWidth(IC_BELL), x = 10 + (89 - bell - 8 - 38) / 2;
    pxIcon(IC_BELL, x + bell / 2.0f, m, f.ink);
    pxSwitch(x + bell + 8 + (89 - bell - 8 - 38) % 2 + 38, m, on, f.ink);
    pxTextButton(101, y, 89, 37, tr(S_SETUP_NEXT), T_SETUP_NEXT, IC_CHECK, PX_DARK);
}

// ---- O7 --------------------------------------------------------------------------------------

void pageReady(int character)
{
    pxRect(0, 0, PX_N, PX_N, 7); // no frame
    pxSpriteInPlace(character ? SP_SETUP_DONE_MOA : SP_SETUP_DONE_DAD);
    pxSpriteInPlace(character ? SP_SETUP_FIST_LEFT_MOA : SP_SETUP_FIST_LEFT_DAD);
    pxSpriteInPlace(character ? SP_SETUP_FIST_RIGHT_MOA : SP_SETUP_FIST_RIGHT_DAD);
    pxSpriteInPlace(SP_SETUP_BURST);
    pxText(PX_TITLE, tr(S_SETUP_DONE), 100, 181, 0, PX_CENTER);
    pxArea(0, 0, PX_N, PX_N, T_ANYWHERE, false);
}

// ---- The theremin -----------------------------------------------------------------------------

void pageTheremin(const char *const *notes, int count, int note, int waves, const char *volume)
{
    pxHeader(tr(S_DEV_THEREMIN), T_BACK);
    if (volume)
        pxPill(190, 23, volume, true);
    PxFace f = pxPanel(10, 39, 180, 58);
    // Filled to the end of the note's share of the way.
    pxBar(17, 44, 166, 11, (note + 1) / (float)count, f.ink);
    if (note >= 0)
    {
        const PxSprite LETTERS[] = {SP_SETUP_NOTE_A, SP_SETUP_NOTE_A, SP_SETUP_NOTE_C, SP_SETUP_NOTE_D,
                                    SP_SETUP_NOTE_E, SP_SETUP_NOTE_E, SP_SETUP_NOTE_G}; // no B or F in the scale
        pxSpriteInPlace(LETTERS[*notes[note] - 'A'], 0, f.ink);
        const PxSprite WAVES[] = {SP_SETUP_WAVES_1, SP_SETUP_WAVES_2, SP_SETUP_WAVES_3};
        if (waves > 0)
            pxSpriteInPlace(WAVES[min(waves, 3) - 1], 0, f.ink);
    }
    else
    {
        pxText(PX_LABEL, tr(S_THEREMIN_HINT_1), 100, 73, f.ink, PX_CENTER);
        pxText(PX_LABEL, tr(S_THEREMIN_HINT_2), 100, 87, f.ink, PX_CENTER);
    }
    // A xylophone, the low notes' bars the longest; the one that sounds is pressed.
    int ink[8], width[8];
    for (int i = 0; i < count; i++)
        ink[i] = pxTextWidth(PX_TITLE, notes[i]);
    pxKeyWidths(ink, count, 180, 2, width);
    for (int i = 0, x = 10; i < count; x += width[i++] + 2)
    {
        int h = 90 - i * 6, pin = 2 + width[i] % 2;
        PxFace k = pxKey(x, 190 - h, width[i], h, i == note);
        pxText(PX_TITLE, notes[i], x + width[i] / 2.0f, 180 + k.d, k.ink, PX_CENTER);
        pxRect(x + (width[i] - pin) / 2, 197 - h + k.d, pin, 2, k.ink);
    }
}
