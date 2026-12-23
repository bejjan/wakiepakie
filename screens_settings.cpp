// Her everyday settings, from the app page's gear: the menu (M2), the alarm's own (M3) and their
// pages (G2a - G2e), in pure black and white (settings_pages.h). System leads to the technical
// settings (screens_tech.cpp), which also lead to the language page (T2) and the tests here.

#include "screens.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "settings_pages.h"

void runDemo(void (*demo)()); // wakiepakie.ino

// ---- Shared ------------------------------------------------------------------

const char *wildName(uint8_t w)
{
    return tr(w == WILD_CALM ? S_SETTINGS_WILD_CALM : w == WILD_WILD ? S_SETTINGS_WILD_WILD : S_SETTINGS_WILD_SILLY);
}

// ---- M2: the menu ----------------------------------------------------------------

void drawSettingsMenu(bool full)
{
    if (!pxBeginPlain())
        return;
    const PageRow ROWS[] = {
        {IC_BELL, tr(S_SETTINGS_ALARM), nullptr, T_SET_ALARM, true},
        {IC_SPEAKER, tr(S_SETTINGS_VOLUME), volumeName(audioGetVolume()), T_SET_VOLUME, true},
        {IC_SUN, tr(S_TECH_LIGHT), nullptr, T_SET_LIGHT, true},
        {IC_GEAR, tr(S_SETTINGS_TECH), nullptr, T_SET_TECH, true},
    };
    pageRows(tr(S_SETTINGS_MENU_TITLE), ROWS, 4, 30);
    pxShow(full);
}

// ---- M3: how the alarm wakes her ---------------------------------------------------

void drawAlarmSettings(bool full)
{
    if (!pxBeginPlain())
        return;
    char tune[40];
    tuneName(tuneIndex, tune, sizeof(tune));
    const PageRow ROWS[] = {
        {IC_FACE, tr(S_SETTINGS_WHO), characterName(character), T_SET_CHARACTER, true},
        {IC_NOTE, tr(S_SETTINGS_TUNE), tune, T_SET_TUNE, true},
        {IC_BOLT, tr(S_SETTINGS_WILD), wildName(wildLevel), T_SET_WILD, true},
        {IC_SHAKE, tr(S_SETTINGS_SHAKE), nullptr, T_SET_SHAKE, false, true, shakeSnooze, tr(S_SETTINGS_SHAKE_HELP)},
        {IC_SUNRISE, tr(S_SETTINGS_SUNRISE), nullptr, T_LIGHT_SUNRISE, false, true, sunriseLight, tr(S_LIGHT_SUNRISE_HELP)},
    };
    pageRows(tr(S_SETTINGS_ALARM), ROWS, 5, 21);
    pxShow(full);
}

// ---- G2e: who wakes her ------------------------------------------------------------

const char *characterName(uint8_t ch)
{
    static const Str NAMES[] = {S_CHARACTER_DAD, S_CHARACTER_MOA};
    return tr(NAMES[ch % CHARACTER_COUNT]);
}

void drawCharacterCards(PxSteps steps, bool chosen)
{
    const PageCard CARDS[] = {
        {SP_CARD_DAD_HAPPY_84, SP_CARD_DAD_HAPPY_84_BLACK, characterName(0), nullptr, T_CHAR_0},
        {SP_CARD_MOA_HAPPY_84, SP_CARD_MOA_HAPPY_84_BLACK, characterName(1), nullptr, T_CHAR_0 + 1},
    };
    pageCards(tr(S_SETTINGS_CHARACTER), CARDS, 2, chosen ? character : -1, nullptr, IC_SPEAKER, 0, steps);
}

void drawCharacterPage(bool full)
{
    if (!pxBeginPlain())
        return;
    drawCharacterCards({0, 0});
    pxShow(full);
}

// ---- G2a: how loud -----------------------------------------------------------------

const char *volumeName(uint8_t v)
{
    static const Str names[] = {S_VOLUME_OFF, S_VOLUME_LOW, S_VOLUME_NORMAL};
    return tr(names[min(v, VOLUME_NORMAL)]);
}

void drawVolumePage(bool full)
{
    if (!pxBeginPlain())
        return;
    const PageCard CARDS[] = {
        {SP_CARD_DAD_SLEEPING_56, SP_CARD_DAD_SLEEPING_56_BLACK, volumeName(VOLUME_OFF), tr(S_VOLUME_OFF_SUB), T_VOLUME_0},
        {SP_CARD_DAD_HAPPY_56, SP_CARD_DAD_HAPPY_56_BLACK, volumeName(VOLUME_LOW), tr(S_VOLUME_LOW_SUB), T_VOLUME_0 + 1},
        {SP_CARD_DAD_LAUGH_56, SP_CARD_DAD_LAUGH_56_BLACK, volumeName(VOLUME_NORMAL), tr(S_VOLUME_NORMAL_SUB),
         T_VOLUME_0 + 2},
    };
    pageCards(tr(S_VOLUME_TITLE), CARDS, 3, audioGetVolume(), tr(S_VOLUME_TEST), IC_SPEAKER, T_VOLUME_TEST);
    pxShow(full);
}

// ---- G2b: which tune -------------------------------------------------------------

static uint8_t tunePage = 0;

// Its first six notes as bars, higher for higher ones.
static void tuneBars(int idx, TuneRow &row)
{
    static Step steps[2 * SONG_STEPS];
    int n = tuneNotes(idx, steps, 2 * SONG_STEPS);
    uint16_t hz[6], lo = 65535, hi = 0;
    row.barCount = 0;
    for (int i = 0; i < n && row.barCount < 6; i++)
        if (steps[i].hz)
        {
            hz[row.barCount++] = steps[i].hz;
            lo = min(lo, steps[i].hz), hi = max(hi, steps[i].hz);
        }
    for (int i = 0; i < row.barCount; i++)
        row.bars[i] = hi > lo ? 3 + (hz[i] - lo) * 10 / (hi - lo) : 3;
}

void drawTunePage(bool full)
{
    if (!pxBeginPlain())
        return;
    int total = tuneCount(), pages = (total + 3) / 4;
    if (tunePage >= pages)
        tunePage = 0;
    char page[8];
    snprintf(page, sizeof(page), "%d/%d", tunePage + 1, pages);
    TuneRow rows[4];
    int n = 0;
    for (; n < 4 && tunePage * 4 + n < total; n++)
    {
        int idx = tuneAt(tunePage * 4 + n);
        tuneName(idx, rows[n].name, sizeof(rows[n].name));
        tuneBars(idx, rows[n]);
        rows[n].chosen = idx == tuneIndex;
        rows[n].own = idx > SONG_TUNE;
    }
    pageTunes(rows, n, pages > 1 ? page : nullptr);
    pxShow(full);
}

// ---- G2c: how wild ----------------------------------------------------------------

void drawWildCards(PxSteps steps, bool chosen)
{
    const PageCard CARDS[] = {
        {SP_CARD_DAD_HAPPY_56, SP_CARD_DAD_HAPPY_56_BLACK, wildName(WILD_CALM), tr(S_WILD_CALM_SUB), T_WILD_0},
        {SP_CARD_DAD_LAUGH_56, SP_CARD_DAD_LAUGH_56_BLACK, wildName(WILD_SILLY), tr(S_WILD_SILLY_SUB), T_WILD_0 + 1},
        {SP_CARD_DAD_SHOCKED_56, SP_CARD_DAD_SHOCKED_56_BLACK, wildName(WILD_WILD), tr(S_WILD_WILD_SUB), T_WILD_0 + 2},
    };
    pageCards(tr(S_SETTINGS_WILD), CARDS, 3, chosen ? wildLevel : -1, nullptr, IC_SPEAKER, 0, steps);
}

void drawWildPage(bool full)
{
    if (!pxBeginPlain())
        return;
    drawWildCards({0, 0});
    pxShow(full);
}

// ---- T2: language, and the tests (both under System) ------------------------------------------

void drawLanguagePage(bool full)
{
    if (!pxBeginPlain())
        return;
    const PageCard CARDS[] = {
        {SP_CARD_DAD_HAPPY_84, SP_CARD_DAD_HAPPY_84_BLACK, languageName(LANG_SV), "Hej!", T_LANG_SV},
        {SP_CARD_DAD_EXCITED_84, SP_CARD_DAD_EXCITED_84_BLACK, languageName(LANG_EN), "Hi!", T_LANG_EN},
    };
    pageCards(tr(S_SETTINGS_LANGUAGE), CARDS, 2, language == LANG_SV ? 0 : 1);
    pxShow(full);
}

void drawTests(bool full)
{
    if (!pxBeginPlain())
        return;
    const PageRow ROWS[] = {{IC_FACE, tr(S_SETTINGS_SCREEN_DEMO), nullptr, T_TEST_SCREEN_DEMO, true},
                            {IC_SPEAKER, tr(S_SETTINGS_SOUND_DEMO), nullptr, T_TEST_SOUND_DEMO, true},
                            {IC_HAND, tr(S_TESTS_TOUCH), nullptr, T_TEST_TOUCH, true},
                            {IC_GAUGE, tr(S_TESTS_EDGE), nullptr, T_TEST_EDGE, true}};
    pageRows(tr(S_DEV_TESTS), ROWS, 4, 30);
    pxShow(full);
}

// ---- Taps --------------------------------------------------------------------------

// Where the back button goes from each settings screen.
static ScreenId parentOf(ScreenId s)
{
    switch (s)
    {
    case SCR_SETTINGS: return SCR_APPS;
    case SCR_THEREMIN: return thereminParent();
    case SCR_LANGUAGE: return SCR_TECH;
    case SCR_CHARACTER:
    case SCR_TUNE:
    case SCR_WILD: return SCR_ALARM_SETTINGS;
    case SCR_TESTS: return SCR_DEV_TOOLS;
    default: return SCR_SETTINGS;
    }
}

void settingsTarget(uint8_t id)
{
    if (id == T_BACK)
    {
        goTo(parentOf(screen));
        return;
    }
    switch (screen)
    {
    case SCR_SETTINGS:
        if (id == T_SET_ALARM)
            goTo(SCR_ALARM_SETTINGS);
        else if (id == T_SET_VOLUME)
            goTo(SCR_VOLUME);
        else if (id == T_SET_LIGHT)
            goTo(SCR_LIGHT);
        else if (id == T_SET_TECH)
            goTo(SCR_TECH);
        break;

    case SCR_ALARM_SETTINGS:
        if (id == T_SET_CHARACTER)
            goTo(SCR_CHARACTER);
        else if (id == T_SET_TUNE)
            goTo(SCR_TUNE);
        else if (id == T_SET_WILD)
            goTo(SCR_WILD);
        else if (id == T_SET_SHAKE || id == T_LIGHT_SUNRISE)
        {
            bool &on = id == T_SET_SHAKE ? shakeSnooze : sunriseLight;
            on = !on;
            saveSettings();
            drawScreen(false);
        }
        break;

    case SCR_VOLUME:
        if (id >= T_VOLUME_0 && id <= T_VOLUME_2)
        {
            audioSetVolume(id - T_VOLUME_0);
            saveSettings();
            drawScreen(false);
            audioPlay(previewSteps, previewStepCount, false);
        }
        else if (id == T_VOLUME_TEST)
            audioPlay(alarmSteps, alarmStepCount, false);
        break;

    case SCR_TUNE:
        if (id >= T_TUNE_ROW_0 && id <= T_TUNE_ROW_3)
        {
            chooseTune(tuneAt(tunePage * 4 + id - T_TUNE_ROW_0));
            drawScreen(false);
            playTuneAt(tuneIndex);
        }
        else if (id == T_TUNE_PAGE)
        {
            tunePage++;
            drawScreen(false);
        }
        else if (id == T_TUNE_PLAY)
            playTuneAt(tuneIndex);
        break;

    case SCR_WILD:
        if (id >= T_WILD_0 && id <= T_WILD_2)
        {
            wildLevel = id - T_WILD_0;
            saveSettings();
            drawScreen(false);
        }
        break;

    case SCR_CHARACTER:
        if (id >= T_CHAR_0 && id < T_CHAR_0 + CHARACTER_COUNT)
        {
            character = id - T_CHAR_0;
            saveSettings();
            drawScreen(false);
        }
        break;

    case SCR_LANGUAGE:
        if (id == T_LANG_SV || id == T_LANG_EN)
        {
            setLanguage(id == T_LANG_SV ? LANG_SV : LANG_EN);
            drawScreen(false);
        }
        break;

    case SCR_TESTS:
        if (id == T_TEST_SCREEN_DEMO)
            runDemo(runScreenDemo);
        else if (id == T_TEST_SOUND_DEMO)
            runDemo(runSoundDemo);
        else if (id == T_TEST_TOUCH)
            runDemo(runTouchTest);
        else if (id == T_TEST_EDGE)
            runDemo(runEdgeTest);
        break;

    default:
        break;
    }
}
