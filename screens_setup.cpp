// First-time setup (design O1-O6), on first boot and after a factory reset:
// language, Wi-Fi (skippable), location, the clock (only without Wi-Fi), the
// first alarm, then "NU KÖR VI!" and the clock. Back on steps 2-5 goes to the
// previous step. Most pieces are TEKNIK's and E2's, drawn here with progress
// dots instead of the usual title bar.

#include "screens.h"

static const unsigned long DONE_MS = 3000; // O6 stays this long

bool isSetupScreen(ScreenId s)
{
    return s >= SCR_SETUP_LANGUAGE && s <= SCR_SETUP_DONE;
}

// Six dots at the top right, filled up to the current step. After a long
// title they close up a little, so they don't run into it.
static void progressDots(int step, int16_t titleEnd = 0)
{
    int16_t pitch = 22, r = 8;
    if (titleEnd > 436)
        pitch = 16, r = 6;
    int16_t first = 576 - 5 * pitch - r;
    for (int k = 0; k < 6; k++)
    {
        int16_t cx = first + pitch * k, cy = 52;
        display.fillCircle(cx, cy, r, BLACK);
        if (k > step)
            display.fillCircle(cx, cy, r - 2, WHITE);
    }
}

// Title with a back button (steps 2-5) and the dots.
static void setupTitle(Str title, int step)
{
    titleBar(tr(title));
    display.setFont(&FreeSansBold24pt8b);
    progressDots(step, 116 + textWidth(tr(title)) + 8);
}

// The step before this one; Wi-Fi set up means the clock step is skipped.
static ScreenId previousStep(ScreenId s)
{
    switch (s)
    {
    case SCR_SETUP_WIFI: return SCR_SETUP_LANGUAGE;
    case SCR_SETUP_LOCATION: return wifiHasCredentials() ? SCR_SETUP_LANGUAGE : SCR_SETUP_WIFI;
    case SCR_SETUP_CLOCK: return SCR_SETUP_LOCATION;
    case SCR_SETUP_ALARM: return wifiHasCredentials() ? SCR_SETUP_LOCATION : SCR_SETUP_CLOCK;
    default: return SCR_SETUP_LANGUAGE;
    }
}

static void goToStep(ScreenId s)
{
    if (s == SCR_SETUP_CLOCK)
        clockEditBegin();
    goTo(s);
}

void drawSetupPage(bool full)
{
    switch (screen)
    {
    case SCR_SETUP_LANGUAGE: // O1: no back button, tapping a card goes on
        outlinedText(tr(S_SETUP_HELLO), 24, 75);
        progressDots(0);
        display.setFont(&FreeSans12pt8b);
        printLeft(tr(S_SETUP_CHOOSE_LANGUAGE), 24, 112);
        drawLanguageCards();
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_SETUP_TAP_CARD), 300, 540);
        break;

    case SCR_SETUP_WIFI: // O2
        setupTitle(S_WIFI_TITLE, 1);
        drawWifiOffBody();
        outlinedButton(24, 498, 552, 80, nullptr, tr(S_SETUP_SKIP), T_SETUP_SKIP);
        break;

    case SCR_SETUP_LOCATION: // O3: all seven cities, a little tighter than T8
        setupTitle(S_SETUP_WHERE, 2);
        drawCityRows(100, 53, 46);
        display.setFont(&FreeSans12pt8b);
        printLeft(tr(S_LOCATION_TIMEZONE_SHORT), 24, 528);
        drawDoneButton(T_SETUP_NEXT, S_SETUP_NEXT);
        break;

    case SCR_SETUP_CLOCK: // O4
        drawStripes(0, 0, 600, 600, 26, 2, BLACK);
        setupTitle(S_CLOCKSET_TITLE, 3);
        drawClockColumns(108, 148, 290);
        drawPanel(24, 470, 270, 100, false, 6);
        iconWifi(56, 504, 30, BLACK);
        display.setFont(&FreeSans12pt8b);
        textLines(tr(S_SETUP_WIFI_SKIPPED_HINT), 86, 502, 26, false);
        drawDoneButton(T_SETUP_NEXT, S_SETUP_NEXT);
        break;

    case SCR_SETUP_ALARM: // O5
        drawStripes(0, 0, 600, 600, 26, 2, BLACK);
        setupTitle(S_ALARM_TITLE, 4);
        drawAlarmEditor();
        drawDoneButton(T_SETUP_NEXT, S_SETUP_NEXT);
        break;

    case SCR_SETUP_DONE: // O6: the thumbs up, then the clock
        drawArt2x(ART_FACE_THUMBSUP, 0, 0, BLACK);
        progressDots(5);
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
            goToStep(wifiHasCredentials() ? SCR_SETUP_LOCATION : SCR_SETUP_WIFI);
        }
        break;

    case SCR_SETUP_WIFI:
        if (id == T_WIFI_CONNECT)
            openWifiSetupFromSetup(); // T5, then back to O3 once connected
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
            goToStep(SCR_SETUP_DONE);
        else
            alarmEditTarget(id);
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
