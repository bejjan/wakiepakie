// Her everyday settings: the menu (G2) and its pages (G2a - G2e), in pure black and white
// (settings_pages.h). System leads to the technical settings (screens_tech.cpp), which also
// lead to the language page (T2) and the tests here.

#include "screens.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "settings_pages.h"

void runDemo(void (*demo)()); // wakiepakie.ino

// ---- Shared ------------------------------------------------------------------

void titleBar(const char *title, const GFXfont *font, bool close)
{
    drawBackButton(20, 16, close);
    addTarget(T_BACK, 20, 16, 80, 76);
    outlinedText(title, 116, 75, false, font);
}

const char *wildName(uint8_t w)
{
    return tr(w == WILD_CALM ? S_SETTINGS_WILD_CALM : w == WILD_WILD ? S_SETTINGS_WILD_WILD : S_SETTINGS_WILD_SILLY);
}

// ---- G2: the menu ----------------------------------------------------------------


void drawSettingsMenu(bool full)
{
    if (!pxBeginPlain())
        return;
    SettingsPage p;
    p.character = characterName(character);
    p.volume = volumeName(audioGetVolume());
    p.volumeOn = audioGetVolume() != VOLUME_OFF;
    p.wild = wildName(wildLevel);
    p.shake = tr(shakeSnooze ? S_COMMON_ON : S_COMMON_OFF);
    p.shakeOn = shakeSnooze;
    tuneName(tuneIndex, p.tune, sizeof(p.tune));
    pageSettings(p);
    pxShow(full);
}

// ---- G2e: who wakes her ------------------------------------------------------------

const char *characterName(uint8_t ch)
{
    static const Str NAMES[] = {S_CHARACTER_DAD, S_CHARACTER_MOA};
    if (ch < sizeof(NAMES) / sizeof(NAMES[0]))
        return tr(NAMES[ch]);
    return CHARACTER_KEYS[ch % CHARACTER_COUNT]; // a character added later, before it has a string
}

void drawCharacterCards(PxSteps steps)
{
    const PageCard CARDS[] = {
        {SP_CARD_DAD_HAPPY_84, SP_CARD_DAD_HAPPY_84_BLACK, characterName(0), nullptr, T_CHAR_0},
        {SP_CARD_MOA_HAPPY_84, SP_CARD_MOA_HAPPY_84_BLACK, characterName(1), nullptr, T_CHAR_0 + 1},
    };
    pageCards(tr(S_SETTINGS_CHARACTER), CARDS, 2, character, nullptr, IC_SPEAKER, 0, steps);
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

// Display order: the user's own tune first, then the built-ins.
static int tuneAt(int position)
{
    bool custom = tuneCount() > BUILTIN_TUNE_COUNT;
    if (custom)
        return position == 0 ? BUILTIN_TUNE_COUNT : position - 1;
    return position;
}

// Its first six notes as bars, higher for higher ones.
static void tuneBars(int idx, TuneRow &row)
{
    static Step steps[48];
    int n = parseRtttl(tuneText(idx), steps, 48, nullptr);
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

// ---- G2d: which clock face ---------------------------------------------------------

void drawClockStylePage(bool full)
{
    titleBar(tr(S_CLOCK_TITLE));
    // Six faces in a 2x3 grid, Kompis first (Update 39; Prickar is gone, Update 33).
    static const uint8_t FACES[] = {FACE_KOMPIS, FACE_NORMAL, FACE_LED, FACE_FUN, FACE_ANALOG, FACE_VIFTA};
    static const int16_t POS[6][2] = {{24, 108}, {312, 108}, {24, 266}, {312, 266}, {24, 424}, {312, 424}};
    for (int k = 0; k < 6; k++)
    {
        uint8_t f = FACES[k];
        int16_t x = POS[k][0], y = POS[k][1];
        drawPanel(x, y, 264, 140, clockFace == f);
        drawClockFacePreview(f, x, y);
        display.setFont(&FreeSans18pt8b);
        printCentered(clockFaceName(f), x + 132, y + 127, 240);
        addTarget(T_FACE_0 + f, x, y, 264, 140);
    }
    show(full);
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
    case SCR_SETTINGS: return homeScreen();
    case SCR_THEREMIN: return thereminParent();
    case SCR_LANGUAGE:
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
        if (id == T_TILE_CHARACTER)
            goTo(SCR_CHARACTER);
        else if (id == T_TILE_SHAKE)
        {
            shakeSnooze = !shakeSnooze;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_TILE_VOLUME)
            goTo(SCR_VOLUME);
        else if (id == T_TILE_TUNE)
            goTo(SCR_TUNE);
        else if (id == T_TILE_WILD)
            goTo(SCR_WILD);
        else if (id == T_TILE_CLOCK)
            goTo(SCR_CLOCK_STYLE);
        else if (id == T_TILE_TECH)
            goTo(SCR_TECH);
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
            playTune(tuneText(tuneIndex));
        }
        else if (id == T_TUNE_PAGE)
        {
            tunePage++;
            drawScreen(false);
        }
        else if (id == T_TUNE_PLAY)
            playTune(tuneText(tuneIndex));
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

    case SCR_CLOCK_STYLE:
        if (id >= T_FACE_0 && id <= T_FACE_LAST)
        {
            clockFace = id - T_FACE_0;
            saveSettings();
            goTo(homeScreen()); // see the new face right away (a full refresh, as always going home)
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
