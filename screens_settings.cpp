// Her everyday settings: the toy-box menu (G2) and its pick-a-face pages
// (G2a-G2d). The black TEKNIK tile opens the technical settings
// (screens_tech.cpp), which also lead to the language page (T2) and the tests
// here.

#include "screens.h"
#include "sprites.h"

void runDemo(void (*demo)()); // wakiepakie.ino

// ---- Shared ------------------------------------------------------------------

void titleBar(const char *title, const GFXfont *font, bool close)
{
    drawBackButton(20, 16, close);
    addTarget(T_BACK, 20, 16, 80, 76);
    outlinedText(title, 116, 75, false, font);
}

static void question(Str s)
{
    display.setFont(&FreeSans18pt8b);
    display.setTextColor(BLACK);
    printLeft(tr(s), 24, 128);
}

// A black rounded action button with an icon and Bold24 label.
static void actionButton(int16_t x, int16_t y, int16_t w, int16_t h, void (*icon)(int16_t, int16_t, int16_t, uint16_t),
                         const char *label, uint8_t id)
{
    fillRoundRectF(x, y, w, h, 16, BLACK);
    display.setFont(&FreeSansBold24pt8b);
    int16_t tw = textWidth(label), total = 46 + tw;
    int16_t left = x + (w - total) / 2;
    icon(left + 18, y + h / 2, 38, WHITE);
    display.setTextColor(WHITE);
    printLeft(label, left + 46, y + h / 2 + 15);
    display.setTextColor(BLACK);
    addTarget(id, x, y, w, h);
}

static const char *wildName(uint8_t w)
{
    return tr(w == WILD_CALM ? S_SETTINGS_WILD_CALM : w == WILD_WILD ? S_SETTINGS_WILD_WILD : S_SETTINGS_WILD_SILLY);
}

// ---- G2: the menu ----------------------------------------------------------------

static const int16_t TILE_W = 260, TILE_H = 100;

// One menu tile; outlinedValue: the value pill is white with a black border
// (the alarm tile's "Av").
static void tile(int16_t x, int16_t y, void (*icon)(int16_t, int16_t, int16_t, uint16_t), Str label,
                 const char *value, uint8_t id, bool dark = false, int16_t w = TILE_W, bool outlinedValue = false)
{
    uint16_t ink = dark ? WHITE : BLACK;
    drawPanel(x, y, w, TILE_H, false, 8, dark ? BLACK : WHITE);
    if (!dark)
    {
        drawStripes(x + 5, y + 5, w - 10, 14, 10, 3, BLACK); // hatched band
        fillRectF(x + 5, y + 19, w - 10, 3, BLACK);
    }
    icon(x + 32, y + 41, 28, ink);

    if (value) // tiles without a value (Teknik) just open their page
    {
        display.setFont(&FreeSans12pt8b);
        char v[32];
        fitText(value, v, sizeof(v), 124);
        int16_t pw = min(150, textWidth(v) + 28);
        drawPill(x + w - 16 - pw, y + 30, pw, 34, v, !dark && !outlinedValue);
    }

    display.setFont(&PixelLabel);
    char l[32];
    fitText(tr(label), l, sizeof(l), w - 32);
    display.setTextColor(ink);
    printLeft(l, x + 16, y + 89);
    display.setTextColor(BLACK);
    addTarget(id, x, y, w, TILE_H);
}

static void iconVolumeTile(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconSpeaker(cx, cy, s, c); }
static void iconWildTile(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconBolt(cx, cy, s, c); }

void drawSettingsMenu(bool full)
{
    drawStripes(0, 0, 600, 600, 26, 2, BLACK);
    titleBar(tr(S_SETTINGS_MENU_TITLE), nullptr, true); // the menu closes: an X, not a back chevron

    char alarm[8], vol[16], tune[32];
    if (alarmEnabled)
        snprintf(alarm, sizeof(alarm), "%02d:%02d", alarmHour, alarmMinute);
    else
        snprintf(alarm, sizeof(alarm), "%s", tr(S_COMMON_OFF_TILE));
    snprintf(vol, sizeof(vol), tr(S_SETTINGS_VOLUME_VALUE), audioGetVolume());
    tuneName(tuneIndex, tune, sizeof(tune));

    const int16_t L = 24, R = 308;
    // The alarm: the time, or "Av" when it's off; it opens set-alarm (E2), which has
    // the PÅ/AV switch. Next to it, who wakes her (Update 25).
    tile(L, 110, iconBell, S_SETTINGS_ALARM_TIME, alarm, T_TILE_ALARM_TIME, false, TILE_W, !alarmEnabled);
    tile(R, 110, iconFace, S_SETTINGS_CHARACTER, characterName(character), T_TILE_CHARACTER);
    tile(L, 226, iconVolumeTile, S_SETTINGS_VOLUME, vol, T_TILE_VOLUME);
    tile(R, 226, iconNote, S_SETTINGS_TUNE, tune, T_TILE_TUNE);
    tile(L, 342, iconWildTile, S_SETTINGS_WILD, wildName(wildLevel), T_TILE_WILD);
    tile(R, 342, iconPalette, S_SETTINGS_CLOCK, clockFaceName(clockFace), T_TILE_CLOCK);
    tile(L, 458, iconSun, S_SETTINGS_SUNRISE, tr(sunriseLight ? S_COMMON_ON : S_COMMON_OFF), T_TILE_SUNRISE);
    tile(R, 458, iconGear, S_SETTINGS_TECH, nullptr, T_TILE_TECH); // Teknik: opens the technical settings
    show(full);
}

// ---- G2e: who wakes her ------------------------------------------------------------

const char *characterName(uint8_t ch)
{
    static const Str NAMES[] = {S_CHARACTER_DAD, S_CHARACTER_MOA};
    if (ch < sizeof(NAMES) / sizeof(NAMES[0]))
        return tr(NAMES[ch]);
    return CHARACTER_KEYS[ch % CHARACTER_COUNT]; // a character added later, before it has a string
}

void drawCharacterPage(bool full)
{
    titleBar(tr(S_CHARACTER_TITLE));
    drawCharacterCards(true);
    show(full);
}

// G2e's question and character cards (also setup O1b, without the badge).
void drawCharacterCards(bool showChoice)
{
    question(S_CHARACTER_QUESTION);
    int chosen = showChoice ? character : -1;
    for (int k = 0; k < CHARACTER_COUNT && k < 2; k++)
    {
        int16_t x = 24 + 288 * k, y = 160, w = 264, h = 345;
        drawPanel(x, y, w, h, chosen == k);
        // The neutral head at 1:1, cropped to its bounds and centred in the card.
        const SpriteImage *head = characterHead(k, EXPR_NEUTRAL, 1);
        if (head)
            drawSpriteImage(head, x + w / 2 - head->x - head->w / 2, y + 22 - head->y);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(characterName(k), x + w / 2, y + 314, w - 24);
        addTarget(T_CHAR_0 + k, x, y, w, h);
    }
}

// ---- G2a: how loud -----------------------------------------------------------------

static const int16_t VOLUME_FACE_X[5] = {82, 168, 262, 372, 494};

void drawVolumePage(bool full)
{
    titleBar(tr(S_VOLUME_TITLE));
    question(S_VOLUME_QUESTION);
    drawPanel(24, 146, 544, 300);
    display.setFont(&FreeSans12pt8b);
    printLeft(tr(S_VOLUME_LOW), 44, 186);
    display.setFont(&FreeSans18pt8b);
    printLeft(tr(S_VOLUME_HIGH), 548 - textWidth(tr(S_VOLUME_HIGH)), 194);

    uint8_t v = audioGetVolume();
    for (int i = 0; i < 5; i++)
    {
        int16_t cx = VOLUME_FACE_X[i];
        bool selected = v == i + 1;
        const Art &a = art((ArtId)(ART_VOL1 + i));
        if (selected)
            drawBurst(cx, 356 - a.h / 2, a.w / 2 + 34, a.h / 2 + 30, WHITE, BLACK);
        drawArt((ArtId)(ART_VOL1 + i), cx - a.w / 2, 356 - a.h, BLACK);
        // Number below the face.
        char n[2] = {(char)('1' + i), 0};
        if (selected)
            gFillCircle(cx, 396, 19, BLACK);
        else
            for (int k = 0; k < 3; k++)
                gDrawCircle(cx, 396, 19 - k, BLACK);
        display.setFont(&FreeSans12pt8b);
        display.setTextColor(selected ? WHITE : BLACK);
        printCentered(n, cx, 404);
        display.setTextColor(BLACK);
        addTarget(T_VOLUME_1 + i, cx - 46, 196, 92, 226);
    }
    actionButton(150, 500, 300, 80, iconSpeaker, tr(S_VOLUME_TEST), T_VOLUME_TEST);
    show(full);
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

static void tuneBars(int idx, int16_t x, int16_t bottom, uint16_t color)
{
    static Step steps[48];
    int n = parseRtttl(tuneText(idx), steps, 48, nullptr);
    uint16_t hz[6];
    int count = 0;
    for (int i = 0; i < n && count < 6; i++)
        if (steps[i].hz)
            hz[count++] = steps[i].hz;
    uint16_t lo = 65535, hi = 0;
    for (int i = 0; i < count; i++)
        lo = min(lo, hz[i]), hi = max(hi, hz[i]);
    for (int i = 0; i < count; i++)
    {
        int16_t h = hi > lo ? 10 + (hz[i] - lo) * 30 / (hi - lo) : 14;
        fillRoundRectF(x + i * 20, bottom - h, 14, h, 3, color);
    }
}

void drawTunePage(bool full)
{
    titleBar(tr(S_TUNE_TITLE));
    int total = tuneCount(), pages = (total + 3) / 4;
    if (tunePage >= pages)
        tunePage = 0;
    if (pages > 1)
    {
        char p[8];
        snprintf(p, sizeof(p), "%d/%d", tunePage + 1, pages);
        display.setFont(&FreeSans18pt8b);
        drawPill(478, 28, 98, 54, p);
        addTarget(T_TUNE_PAGE, 478, 28, 98, 54);
    }

    for (int k = 0; k < 4; k++)
    {
        int position = tunePage * 4 + k;
        if (position >= total)
            break;
        int idx = tuneAt(position);
        int16_t y = 112 + 98 * k;
        bool selected = idx == tuneIndex;
        drawPanel(24, y, 544, 82, false, 6, selected ? BLACK : WHITE);
        uint16_t ink = selected ? WHITE : BLACK;
        iconNote(66, y + 41, 40, ink);
        char name[32], fitted[32];
        tuneName(idx, name, sizeof(name));
        display.setFont(&FreeSans18pt8b);
        fitText(name, fitted, sizeof(fitted), 296);
        display.setTextColor(ink);
        printLeft(fitted, 112, y + 53);
        display.setTextColor(BLACK);
        tuneBars(idx, 424, y + 62, ink);
        addTarget(T_TUNE_ROW_0 + k, 24, y, 544, 82);
    }
    actionButton(150, 510, 300, 76, iconNote, tr(S_TUNE_PLAY), T_TUNE_PLAY);
    show(full);
}

// ---- G2c: how wild ----------------------------------------------------------------

void drawWildPage(bool full)
{
    titleBar(tr(S_WILD_TITLE));
    drawWildCards(true);
    show(full);
}

// G2c's question and Lugn / Busig / VILD! cards (also setup O6, without the badge).
void drawWildCards(bool showChoice)
{
    question(S_WILD_QUESTION);
    static const Str subs[3] = {S_WILD_CALM_SUB, S_WILD_SILLY_SUB, S_WILD_WILD_SUB};
    for (int i = 0; i < 3; i++)
    {
        int16_t x = 24 + 188 * i, y = 150, w = 172, h = 420;
        bool selected = showChoice && wildLevel == i;
        drawPanel(x, y, w, h, selected);
        const Art &a = art((ArtId)(ART_WILD_LUGN + i));
        if (i == WILD_WILD)
        {
            // Hazard stripes, with white boxes for the face and the words.
            drawStripes(x + 10, y + 10, w - 20, h - 20, 24, 5, BLACK);
            fillRoundRectF(x + 16, y + 28, w - 32, 176, 10, BLACK);
            fillRoundRectF(x + 20, y + 32, w - 40, 168, 8, WHITE);
            fillRoundRectF(x + 14, y + 252, w - 28, 102, 10, BLACK);
            fillRoundRectF(x + 18, y + 256, w - 36, 94, 8, WHITE);
        }
        drawArt((ArtId)(ART_WILD_LUGN + i), x + (w - a.w) / 2, y + 40, BLACK);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(wildName(i), x + w / 2, y + 300, w - 36);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(subs[i]), x + w / 2, y + 334, w - 20);
        addTarget(T_WILD_0 + i, x, y, w, h);
    }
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

// ---- G2e: language ----------------------------------------------------------------

void drawLanguageCards()
{
    static const char *const GREETING[LANG_COUNT] = {"Hej!", "Hi!"};
    for (int l = 0; l < LANG_COUNT; l++)
    {
        int16_t x = 24 + 288 * l, y = 165; // centred under the header (Update 21)
        drawPanel(x, y, 264, 350, language == l);
        drawSpeechBox(x + 96, y + 26, 150, 84, 4, x + 108, y + 128);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(GREETING[l], x + 171, y + 84);
        drawArt(l == LANG_SV ? ART_LANG_SV : ART_LANG_EN, x + 18, y + 130, BLACK);
        printCentered(languageName(l), x + 132, y + 318, 240);
        addTarget(l == LANG_SV ? T_LANG_SV : T_LANG_EN, x, y, 264, 350);
    }
}

void drawLanguagePage(bool full)
{
    drawBackButton(20, 16);
    addTarget(T_BACK, 20, 16, 80, 76);
    outlinedText(tr(S_LANGUAGE_TITLE_BIG), 116, 75);
    display.setFont(&PixelTitle);
    int16_t after = 116 + textWidth(tr(S_LANGUAGE_TITLE_BIG)) + 26;
    display.setFont(&FreeSans18pt8b);
    printLeft(tr(S_LANGUAGE_TITLE_SMALL), after, 66);

    drawLanguageCards();
    show(full);
}

// ---- Tests (under TEKNIK) ------------------------------------------------------------

static void testPanel(int16_t x, int16_t y, Str label, uint8_t id)
{
    drawPanel(x, y, 260, 140);
    display.setFont(&FreeSans18pt8b);
    printCentered(tr(label), x + 130, y + 80, 230);
    addTarget(id, x, y, 260, 140);
}

void drawTests(bool full)
{
    titleBar(tr(S_TESTS_TITLE));
    testPanel(24, 130, S_SETTINGS_SCREEN_DEMO, T_TEST_SCREEN_DEMO);
    testPanel(308, 130, S_SETTINGS_SOUND_DEMO, T_TEST_SOUND_DEMO);
    testPanel(24, 300, S_TESTS_TOUCH, T_TEST_TOUCH);
    testPanel(308, 300, S_TESTS_EDGE, T_TEST_EDGE);
    show(full);
}

// ---- Taps --------------------------------------------------------------------------

// Where the back button goes from each settings screen.
static ScreenId parentOf(ScreenId s)
{
    switch (s)
    {
    case SCR_SETTINGS: return homeScreen();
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
        if (id == T_TILE_ALARM_TIME)
            openSetAlarm(SCR_SETTINGS);
        else if (id == T_TILE_CHARACTER)
            goTo(SCR_CHARACTER);
        else if (id == T_TILE_SUNRISE)
        {
            sunriseLight = !sunriseLight;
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
        if (id >= T_VOLUME_1 && id <= T_VOLUME_5)
        {
            audioSetVolume(id - T_VOLUME_1 + 1);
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
