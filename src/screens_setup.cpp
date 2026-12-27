// First-time setup (design O1-O7, with O1b), on first boot and after a factory reset, once she has
// started it from the sleeping face (gift.h):
// language, who wakes her (O1b), Wi-Fi (skippable; the network is picked and its password
// typed on the clock, T5b/T5c), location, the clock (only without Wi-Fi), the
// first alarm, how wild, then "NU KÖR VI!" and the clock. Back on steps 2-6 goes to the
// previous step. Drawn by setup_pages.cpp and settings_pages.cpp, always by day.

#include "gift.h"
#include "light.h"
#include "pixel_panel.h"
#include "screens.h"
#include "setup_pages.h"
#include "show_pages.h"
#include "characters.h"

static const unsigned long DONE_MS = 3000; // O7 stays this long
static const unsigned long AWAKE_MS = 2000; // O0b, from when it can be seen
static unsigned long awakeAt = 0;
static const Step AWAKE[] = {{784, 90}, {1047, 90}, {1319, 90}, {1568, 260}};
// Without a tap: woken by something in the box, so back to sleep. Longer once a language is picked (that,
// too, can have been the wrapping).
static const unsigned long NOBODY_MS = 120000, NOBODY_LATER_MS = 300000;

bool isSetupScreen(ScreenId s)
{
    return (s >= SCR_SETUP_LANGUAGE && s <= SCR_SETUP_DONE) || s == SCR_GIFT || s == SCR_GIFT_AWAKE;
}

// Replayed from the developer tools: every step is shown, Wi-Fi too, even with a network saved.
static bool rehearsing = false;
static bool unwrapped = false; // started from the sleeping face
// Until one is picked, no card is marked: it's the first time.
static bool characterChosen = false, wildChosen = false;

void setupRehearse()
{
    unwrapped = false;
    rehearsing = true;
    characterChosen = wildChosen = false;
}

bool setupRehearsing()
{
    return rehearsing;
}

void setupRehearsalOver()
{
    if (rehearsing)
        setupDone = true;
    rehearsing = false;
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

void setupSteps(int step, int *at, int *count)
{
    if (step <= 1)
        wifiInPath = !skipWifiStep(); // not decided yet: as things stand
    bool noWifi = !wifiInPath, noClock = wifiHasCredentials();
    *count = SETUP_STEPS - noWifi - noClock;
    *at = step - (noWifi && step > 2) - (noClock && step > 4);
}

static PxSteps steps(int step)
{
    PxSteps s;
    setupSteps(step, &s.at, &s.count);
    s.at++; // this one too
    return s;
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
    const bool gift = screen == SCR_GIFT || screen == SCR_GIFT_AWAKE;
    if (!(gift ? pxBeginTitle() : pxBeginPlain()))
        return;
    switch (screen)
    {
    case SCR_GIFT:
        pageGift(tr(S_GIFT_START), giftBell(), giftHeld());
        if (giftHeld())
            pxQuick();
        break;

    case SCR_GIFT_AWAKE:
        pageGiftAwake(tr(S_GIFT_AWAKE));
        break;

    case SCR_SETUP_LANGUAGE: // O1: tapping a language goes on
        pageHello(character, steps(0));
        break;

    case SCR_SETUP_CHARACTER: // O1b: "Vem väcker?"
        drawCharacterCards(steps(1), characterChosen);
        break;

    case SCR_SETUP_WIFI: // O2: "Ska vi använda Wi-Fi?" - yes (pick the network here), or no thanks
        pageAskWifi(character, steps(2));
        break;

    case SCR_SETUP_LOCATION: // O3
    {
        const char *names[CITY_COUNT];
        for (int i = 0; i < CITY_COUNT; i++)
            names[i] = CITIES[i].name;
        pageWhere(names, CITY_COUNT, cityIndex, steps(3));
        break;
    }

    case SCR_SETUP_CLOCK: // O4
    {
        char value[5][8];
        clockEditValues(value);
        pageSetClock(value, steps(4));
        break;
    }

    case SCR_SETUP_ALARM: // O5
    {
        const Alarm &a = firstAlarm();
        pageFirstAlarm(a.hour, a.minute, a.on, steps(5));
        break;
    }

    case SCR_SETUP_WILD: // O6: how wild; tapping a card goes on
        drawWildCards(steps(6), wildChosen);
        break;

    case SCR_SETUP_DONE: // O7: both fists up, then the clock
        pageUp(character, tr(S_SETUP_DONE)); // O7
        break;

    default:
        break;
    }
    pxShow(full);
}

static void finishSetup()
{
    setupDone = true;
    rehearsing = unwrapped = false;
    saveSettings();
    Serial.println("First-time setup done");
    goTo(homeScreen());
}

void setupUnwrap()
{
    characterChosen = wildChosen = false;
    unwrapped = true;
    screen = SCR_GIFT_AWAKE; // the light comes on with the picture
    touchLight();
    goTo(SCR_GIFT_AWAKE, true);
    awakeAt = millis();
    audioPlay(AWAKE, sizeof(AWAKE) / sizeof(*AWAKE), false);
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
    case SCR_GIFT_AWAKE: // a tap skips it
        goTo(SCR_SETUP_LANGUAGE);
        break;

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
            characterChosen = true;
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
            wildChosen = true;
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
    else if (screen == SCR_GIFT_AWAKE && millis() - awakeAt > AWAKE_MS && !touchIsDown())
        goTo(SCR_SETUP_LANGUAGE);
    else if (unwrapped && isSetupScreen(screen) && screen != SCR_GIFT && screen != SCR_GIFT_AWAKE && !touchIsDown() &&
             millis() - lastInteraction > (screen == SCR_SETUP_LANGUAGE ? NOBODY_MS : NOBODY_LATER_MS))
        goTo(SCR_GIFT, true);
}
