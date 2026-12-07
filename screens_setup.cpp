// First-time setup (design O1-O7, with O1b), on first boot and after a factory reset:
// language, who wakes her (O1b), Wi-Fi (skippable; the network is picked and its password
// typed on the clock, T5b/T5c), location, the clock (only without Wi-Fi), the
// first alarm, how wild, then "NU KÖR VI!" and the clock. Back on steps 2-6 goes to the
// previous step. Most pieces are System's, E2's and G2c's, drawn here with progress
// dots instead of the usual title bar.

#include "screens.h"
#include "sprites.h"

static const unsigned long DONE_MS = 3000; // O7 stays this long

bool isSetupScreen(ScreenId s)
{
    return s >= SCR_SETUP_LANGUAGE && s <= SCR_SETUP_DONE;
}

// Replayed from the developer tools: every step is shown, Wi-Fi too, even with a network saved.
static bool rehearsing = false;

void setupRehearse()
{
    rehearsing = true;
}

// A saved network skips the Wi-Fi question (O2), except in a replay.
static bool skipWifiStep()
{
    return wifiHasCredentials() && !rehearsing;
}

// Whether this run shows the Wi-Fi question (O2): decided when "Vem väcker?" goes on, so a
// network saved during setup doesn't take the step back out of the count.
static bool wifiInPath = true;

// Dots at the top right, one per step this run shows, filled up to the current one. The
// steps are numbered as if all were shown (O1 = 0 ... O7 = 7); the Wi-Fi question and the
// clock (O4, only without Wi-Fi) drop out when they're skipped.
static const int SETUP_STEPS = 8;

static void progressDots(int step)
{
    if (step <= 1)
        wifiInPath = !skipWifiStep(); // not decided yet: as things stand
    bool noWifi = !wifiInPath, noClock = wifiHasCredentials();
    int count = SETUP_STEPS - noWifi - noClock;
    int at = step - (noWifi && step > 2) - (noClock && step > 4);
    const int16_t pitch = 20, r = 8;
    LayoutOff off; // final coordinates (Update 36): 16 px dots, top-left x 412 + 20k, y 51
    const int16_t first = 420 + pitch * (SETUP_STEPS - count); // right-aligned, as with eight
    for (int k = 0; k < count; k++)
    {
        int16_t cx = first + pitch * k, cy = 59;
        gFillCircle(cx, cy, r, BLACK);
        if (k > at)
            gFillCircle(cx, cy, r - 2, WHITE);
    }
}

void setupProgressDots(int step)
{
    progressDots(step);
}

// Title with a back button (steps 2-5) and the dots.
static void setupTitle(Str title, int step)
{
    // A title that would run into the dots (left edge 412) gets the smaller pixel size.
    display.setFont(&PixelTitle);
    bool fits = lay(116) + textWidth(tr(title)) + 8 <= 412 - 8;
    titleBar(tr(title), fits ? nullptr : &PixelLabel);
    progressDots(step);
}

// The step before this one; Wi-Fi set up means the clock step is skipped.
static ScreenId previousStep(ScreenId s)
{
    switch (s)
    {
    case SCR_SETUP_CHARACTER: return SCR_SETUP_LANGUAGE;
    case SCR_SETUP_WIFI: return SCR_SETUP_CHARACTER;
    case SCR_SETUP_LOCATION: return wifiInPath ? SCR_SETUP_WIFI : SCR_SETUP_CHARACTER;
    case SCR_SETUP_CLOCK: return SCR_SETUP_LOCATION;
    case SCR_SETUP_WILD: return SCR_SETUP_ALARM;
    case SCR_SETUP_ALARM:
        return wifiHasCredentials() ? SCR_SETUP_LOCATION : SCR_SETUP_CLOCK;
    default: return SCR_SETUP_LANGUAGE;
    }
}

// A speech bubble with a 5 px outline, a solid shadow and a tail down to (tipX, tipY),
// leaving the bottom edge between baseX0 and baseX1.
static void bubble(int16_t x, int16_t y, int16_t w, int16_t h, int16_t baseX0, int16_t baseX1, int16_t tipX,
                   int16_t tipY)
{
    if (layoutOn())
    {
        LayoutOff off;
        bubble(lay(x), lay(y), layLen(x, w), layLen(y, h), lay(baseX0), lay(baseX1), lay(tipX), lay(tipY));
        return;
    }
    const int16_t r = 28, b = 5, bottom = y + h;
    fillRoundRectF(x + 6, y + 6, w, h, r, BLACK); // shadow
    gFillTriangle(baseX0 - b, bottom - b, baseX1 + b, bottom - b, tipX, tipY, BLACK);
    fillRoundRectF(x, y, w, h, r, BLACK);
    fillRoundRectF(x + b, y + b, w - 2 * b, h - 2 * b, r - b, WHITE);
    // The inside of the tail, its tip pulled in so the outline stays 5 px thick.
    float mx = (baseX0 + baseX1) / 2.0f, len = tipY - bottom;
    int16_t innerTipX = tipX + (int16_t)((mx - tipX) * 2.4f * b / len), innerTipY = tipY - 2.4f * b;
    gFillTriangle(baseX0, bottom - b - 1, baseX1, bottom - b - 1, innerTipX, innerTipY, WHITE);
}

// O3's seven cities, two to a row; the chosen one is black.
static void drawCityGrid()
{
    for (int k = 0; k < CITY_COUNT; k++)
    {
        int16_t x = 24 + 288 * (k % 2), y = 104 + 82 * (k / 2);
        bool chosen = k == cityIndex;
        fillRoundRectF(x + 8, y + 8, 264, 68, 14, BLACK); // shadow
        fillRoundRectF(x, y, 264, 68, 14, BLACK);
        if (!chosen)
            fillRoundRectF(x + 4, y + 4, 256, 60, 11, WHITE);
        display.setFont(&FreeSans18pt8b); // Bold24 doesn't fit "Stockholm"; one size for all
        display.setTextColor(chosen ? WHITE : BLACK);
        printCentered(CITIES[k].name, x + 132, y + 45, 248);
        display.setTextColor(BLACK);
        addTarget(T_CITY_0 + k, x, y, 264, 68);
    }
}

static void goToStep(ScreenId s)
{
    if (s == SCR_SETUP_CLOCK)
        clockEditBegin();
    goTo(s);
    if (s == SCR_SETUP_WIFI && wifiScannedCount() == 0)
        wifiScanStart(); // while she reads the question, so "JA!" finds the list ready
}

void drawSetupPage(bool full)
{
    switch (screen)
    {
    case SCR_SETUP_LANGUAGE: // O1: the avatar holds up both languages; tapping one goes on
    {
        progressDots(0);
        static const char *const GREETING[LANG_COUNT] = {"Hej!", "Hi!"};
        for (int l = 0; l < LANG_COUNT; l++)
        {
            int16_t x = 24 + 288 * l;
            if (l == 0)
                bubble(x, 96, 264, 160, 202, 246, 262, 300);
            else
                bubble(x, 96, 264, 160, 354, 398, 338, 300);
            display.setFont(&FreeSans18pt8b);
            printCentered(GREETING[l], x + 132, 146, 240);
            display.setFont(&FreeSansBold24pt8b);
            printCentered(languageName(l), x + 132, 212, 240);
            addTarget(l == LANG_SV ? T_LANG_SV : T_LANG_EN, x, 96, 264, 160);
        }
        drawArt(ART_FACE_PRESENT, 80, 300, BLACK);
        break;
    }

    case SCR_SETUP_CHARACTER: // O1b: Vem väcker? (the G2e cards, no badge)
        setupTitle(S_CHARACTER_TITLE, 1);
        drawCharacterCards(false);
        break;

    case SCR_SETUP_WIFI: // O2: "Ska vi använda Wi-Fi?" - yes (pick the network here), or no thanks
    {
        setupTitle(S_WIFI_TITLE, 2);
        drawArt(ART_HEAD_THINKING, 4, 298, BLACK);
        bubble(24, 108, 552, 168, 108, 150, 128, 318);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(tr(S_SETUP_WIFI_QUESTION), 300, 166, 520);
        display.setFont(&FreeSans12pt8b);
        textLines(tr(S_SETUP_WIFI_WHY), 300, 214, 29, true);

        fillRoundRectF(276, 318, 300, 128, 18, BLACK);
        display.setTextColor(WHITE);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(tr(S_SETUP_WIFI_YES), 426, 386, 280);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_SETUP_WIFI_YES_SUB), 426, 422, 280);
        display.setTextColor(BLACK);
        addTarget(T_WIFI_CONNECT, 276, 318, 300, 128);

        fillRoundRectF(282, 476, 300, 104, 18, BLACK); // shadow
        fillRoundRectF(276, 470, 300, 104, 18, BLACK);
        fillRoundRectF(281, 475, 290, 94, 13, WHITE);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(tr(S_SETUP_WIFI_NO), 426, 522, 280);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_SETUP_WIFI_NO_SUB), 426, 556, 280);
        addTarget(T_SETUP_SKIP, 276, 470, 300, 104);
        break;
    }

    case SCR_SETUP_LOCATION: // O3: the cities in two columns
        setupTitle(S_SETUP_WHERE, 3);
        drawCityGrid();
        display.setFont(&FreeSans12pt8b);
        printLeft(tr(S_LOCATION_TIMEZONE_SHORT), 24, 528);
        drawDoneButton(T_SETUP_NEXT, S_SETUP_NEXT);
        break;

    case SCR_SETUP_CLOCK: // O4
        drawStripes(0, 0, 600, 600, 26, 2, BLACK);
        setupTitle(S_CLOCKSET_TITLE, 4);
        drawClockColumns(108, 148, 290);
        drawPanel(24, 470, 270, 100, false, 6);
        iconWifi(56, 504, 30, BLACK);
        display.setFont(&FreeSans12pt8b);
        textLines(tr(S_SETUP_WIFI_SKIPPED_HINT), 86, 502, 26, false);
        drawDoneButton(T_SETUP_NEXT, S_SETUP_NEXT);
        break;

    case SCR_SETUP_ALARM: // O5
        drawStripes(0, 0, 600, 600, 26, 2, BLACK);
        setupTitle(S_ALARM_TITLE, 5);
        drawAlarmEditor();
        drawDoneButton(T_SETUP_NEXT, S_SETUP_NEXT);
        break;

    case SCR_SETUP_WILD: // O6: how wild; tapping a card goes on
        setupTitle(S_WILD_TITLE, 6);
        drawWildCards(false);
        break;

    case SCR_SETUP_DONE: // O7: the thumbs up, then the clock
        drawArt2x(ART_FACE_THUMBSUP, 0, 0, BLACK);
        progressDots(7);
        drawBurst(300, 548, 280, 44, WHITE, BLACK);
        display.setFont(&FreeSansBold24pt8b);
        printCentered(tr(S_SETUP_DONE), 300, 561, 480);
        addTarget(T_ANYWHERE, 0, 0, 600, 600);
        break;

    default:
        break;
    }
    show(full);
}

static void finishSetup()
{
    setupDone = true;
    rehearsing = false;
    saveSettings();
    Serial.println("First-time setup done");
    goTo(homeScreen());
}

void setupTarget(uint8_t id)
{
    if (id == T_BACK)
    {
        goToStep(previousStep(screen));
        return;
    }
    switch (screen)
    {
    case SCR_SETUP_LANGUAGE:
        if (id == T_LANG_SV || id == T_LANG_EN)
        {
            setLanguage(id == T_LANG_SV ? LANG_SV : LANG_EN);
            goToStep(SCR_SETUP_CHARACTER);
        }
        break;

    case SCR_SETUP_CHARACTER: // O1b: a tap chooses who wakes her and goes on
        if (id >= T_CHAR_0 && id < T_CHAR_0 + CHARACTER_COUNT)
        {
            character = id - T_CHAR_0;
            saveSettings();
            wifiInPath = !skipWifiStep();
            goToStep(wifiInPath ? SCR_SETUP_WIFI : SCR_SETUP_LOCATION);
        }
        break;

    case SCR_SETUP_WIFI:
        if (id == T_WIFI_CONNECT)
            openWifiListFromSetup(); // the network list and the keyboard, then O3 once connected
        else if (id == T_SETUP_SKIP)
            goToStep(SCR_SETUP_LOCATION);
        break;

    case SCR_SETUP_LOCATION:
        if (id >= T_CITY_0 && id < T_CITY_0 + CITY_COUNT)
        {
            setCity(id - T_CITY_0);
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_SETUP_NEXT)
            goToStep(wifiHasCredentials() ? SCR_SETUP_ALARM : SCR_SETUP_CLOCK);
        break;

    case SCR_SETUP_CLOCK:
        if (id == T_SETUP_NEXT)
        {
            clockEditSave();
            goToStep(SCR_SETUP_ALARM);
        }
        else
            clockEditTarget(id);
        break;

    case SCR_SETUP_ALARM:
        if (id == T_SETUP_NEXT)
            goToStep(SCR_SETUP_WILD);
        else
            alarmEditTarget(id);
        break;

    case SCR_SETUP_WILD:
        if (id >= T_WILD_0 && id <= T_WILD_2)
        {
            wildLevel = id - T_WILD_0;
            saveSettings();
            goToStep(SCR_SETUP_DONE);
        }
        break;

    case SCR_SETUP_DONE:
        finishSetup();
        break;

    default:
        break;
    }
}

void setupTick()
{
    if (screen == SCR_SETUP_DONE && millis() - lastInteraction > DONE_MS)
        finishSetup();
}
