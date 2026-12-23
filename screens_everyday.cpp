// Everyday screens: clock (E1 digital, E1b analog), set alarm (E2, E2c),
// night (E3) and "too early" (E4). Also the screen dispatcher and the
// time-based behaviour every screen shares.

#include "screens.h"
#include "greetings.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "timers.h"
#include "wave.h"
#include "sprites.h"
#include "weather.h"

ScreenId screen = SCR_CLOCK;
unsigned long lastInteraction = 0;

static unsigned long enteredAt = 0; // millis() when the current screen was entered
static unsigned long nightOverrideUntil = 0;
static int lastMinute = -1;

// ---- Time --------------------------------------------------------------------

static int weekdayThen = 0;

// Each of the RTC's numbers is read on its own: if the hour turned in between, 07:59 would
// come out as 07:00 (and yesterday's weekday with today's time), so then once more.
int nowMinuteOfDay()
{
    int h, m, tries = 0;
    do
    {
        display.rtc.getRtcData();
        weekdayThen = (display.rtc.getWeekday() + 6) % 7;
        h = display.rtc.getHour();
        m = display.rtc.getMinute();
    } while (display.rtc.getHour() != h && ++tries < 3);
    return h * 60 + m;
}

static int weekdayNow() // 0 Monday; as of the last nowMinuteOfDay()
{
    return weekdayThen;
}

const Alarm *nextAlarm(int *until)
{
    int m = nowMinuteOfDay(), i = alarmNext(weekdayNow(), m, until);
    return i < 0 ? nullptr : &alarms[i];
}

static DayPhase shownClockPhase = PHASE_DAY; // the phase the clock face was last drawn for
static unsigned long tickleUntil = 0;         // Kompis laughs for a moment after a tap
static WeatherMood shownWeather = WEATHER_NONE; // the weather sky the clock was last drawn with

// Kompis follows the weather in the daytime only (Update 40): dusk, dawn and night win.
static WeatherMood clockWeather(DayPhase phase)
{
    return clockFace == FACE_KOMPIS && phase == PHASE_DAY ? weatherMood() : WEATHER_NONE;
}

// m within [from, to) on a 24-hour circle.
static bool inSpan(int m, int from, int to)
{
    from = (from % 1440 + 1440) % 1440, to = (to % 1440 + 1440) % 1440;
    return from <= to ? (m >= from && m < to) : (m >= from || m < to);
}

// Night (design Update 31): from "Natten börjar" to "Natten slutar", or until
// the first alarm of that night, if that rings before.
bool nightWindow(int *start, int *end)
{
    *start = nightStartMinute;
    *end = nightEndMinute;
    int m = nowMinuteOfDay(), alarm = alarmInNight(*start, *end, weekdayNow(), m);
    if (alarm >= 0)
        *end = alarm;
    return *start != *end;
}

// Set when the wake-up show ends: she's up, so the night is over for now.
static unsigned long wokeAt = 0;

void wokeUp()
{
    wokeAt = millis();
    if (!wokeAt)
        wokeAt = 1;
}

void forgetWokeUp()
{
    wokeAt = 0;
}

// After the show, the clock goes to the morning (dawn, or day if dawn is off)
// for the dawn's length (an hour if it has none), even if it's still night by
// the clock: a test alarm in the evening, or a night that ends later than the
// alarm. Then the night comes back if it's still on.
static bool justWokeUp()
{
    unsigned long span = (dawnMinutes ? dawnMinutes : 60) * 60000UL;
    if (wokeAt && millis() - wokeAt < span)
        return true;
    wokeAt = 0;
    return false;
}

static DayPhase nightPhase()
{
    return justWokeUp() ? (dawnMinutes ? PHASE_DAWN : PHASE_DAY) : PHASE_NIGHT;
}

DayPhase dayPhase(int m)
{
    if (devMode && devPhase >= 0)
        return devPhase == PHASE_NIGHT ? nightPhase() : (DayPhase)devPhase; // forced from the developer tools
    int start, end;
    if (!nightWindow(&start, &end))
        return PHASE_DAY;
    if (inSpan(m, start, end))
        return nightPhase();
    if (duskMinutes && inSpan(m, start - duskMinutes, start))
        return PHASE_DUSK;
    if (dawnMinutes && inSpan(m, end, end + dawnMinutes))
        return PHASE_DAWN;
    return PHASE_DAY;
}

bool invertedAtNight(ScreenId s)
{
    // Never during first-time setup, the Wi-Fi pages it opens included.
    if (!setupDone || s == SCR_NIGHT || s == SCR_TOO_EARLY || s == SCR_SHOW || isSetupScreen(s))
        return false;
    return isNight(nowMinuteOfDay());
}

// A build without framedump.cpp's version (an older simulator) just doesn't invert.
__attribute__((weak)) void invertFrame() {}

bool isNight(int m)
{
    return dayPhase(m) == PHASE_NIGHT;
}

ScreenId homeScreen()
{
    if (!setupDone)
        return SCR_SETUP_LANGUAGE; // first boot, or after a factory reset
    if (nightOverrideUntil && (long)(millis() - nightOverrideUntil) < 0)
        return SCR_CLOCK;
    nightOverrideUntil = 0;
    return isNight(nowMinuteOfDay()) ? SCR_NIGHT : SCR_CLOCK;
}

// A tap on the sleeping face at night: awake for as long as the tap's light is on.
static unsigned long wokenUntil = 0;

bool nightAwake()
{
    return waveAwake() || (wokenUntil && (long)(millis() - wokenUntil) < 0);
}

// Awake as after a tap, for the clock being moved (moved.cpp).
void nightFaceWake()
{
    bool was = nightAwake();
    wokenUntil = millis() + TOUCH_LIGHT_MS;
    if (screen == SCR_NIGHT && !was)
        drawScreen(false);
}

void everydayLongPress()
{
    if (screen != SCR_NIGHT && screen != SCR_TOO_EARLY)
        return;
    nightOverrideUntil = millis() + 180000;
    goTo(SCR_CLOCK);
}

// ---- Dispatcher --------------------------------------------------------------

unsigned long drawStartedAt = 0;

bool drawsHeld = false;

void drawScreen(bool full)
{
    if (drawsHeld)
        return;
    drawStartedAt = millis();
    clearTargets();
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(BLACK);
    switch (screen)
    {
    case SCR_CLOCK: drawClock(full); break;
    case SCR_SET_ALARM: drawSetAlarm(full); break;
    case SCR_ALARM_CONFIRM: drawAlarmConfirm(full); break;
    case SCR_ALARMS: drawAlarmsPage(full); break;
    case SCR_STOPWATCH: drawStopwatchPage(full); break;
    case SCR_TIMER: drawTimerPage(full); break;
    case SCR_TIMER_UP: drawTimerUpPage(full); break;
    case SCR_NIGHT: drawNight(full); break;
    case SCR_TOO_EARLY: drawTooEarly(full); break;
    case SCR_SETTINGS: drawSettingsMenu(full); break;
    case SCR_VOLUME: drawVolumePage(full); break;
    case SCR_TUNE: drawTunePage(full); break;
    case SCR_WILD: drawWildPage(full); break;
    case SCR_CLOCK_STYLE: drawClockStylePage(full); break;
    case SCR_TECH: drawTechMenu(full); break;
    case SCR_LANGUAGE: drawLanguagePage(full); break;
    case SCR_NIGHT_MODE: drawNightModePage(full); break;
    case SCR_WIFI_OFF: drawWifiOffPage(full); break;
    case SCR_WIFI_ON: drawWifiOnPage(full); break;
    case SCR_UPDATE: drawUpdatePage(full); break;
    case SCR_TESTS: drawTests(full); break;
    case SCR_LOCATION: drawLocationPage(full); break;
    case SCR_CLOCK_SET: drawClockSetPage(full); break;
    case SCR_RESET: drawResetPage(full); break;
    case SCR_SETUP_LANGUAGE:
    case SCR_SETUP_CHARACTER:
    case SCR_SETUP_WIFI:
    case SCR_SETUP_LOCATION:
    case SCR_SETUP_CLOCK:
    case SCR_SETUP_ALARM:
    case SCR_SETUP_WILD:
    case SCR_SETUP_DONE: drawSetupPage(full); break;
    case SCR_CHARACTER: drawCharacterPage(full); break;
    case SCR_NIGHT_START:
    case SCR_NIGHT_END: drawNightTimePage(full); break;
    case SCR_WIFI_LIST: drawWifiListPage(full); break;
    case SCR_WIFI_KEYBOARD: drawWifiKeyboardPage(full); break;
    case SCR_ADVANCED: drawAdvancedPage(full); break;
    case SCR_LIGHT: drawLightPage(full); break;
    case SCR_THEREMIN: drawThereminPage(full); break;
    case SCR_WEATHER: drawWeatherPage(full); break;
    case SCR_WEATHER_DAYS: drawWeatherDaysPage(full); break;
    case SCR_AIR: drawAirPage(full); break;
    case SCR_WEATHER_DAY: drawWeatherDayPage(full); break;
    case SCR_MUSIC: drawSongsPage(full); break;
    case SCR_SONG_EDIT: drawSongEditor(full); break;
    case SCR_SONG: drawSongPage(full); break;
    case SCR_SONG_NAME: drawNameKeyboardPage(full); break;
    case SCR_SONG_DELETE: drawDeleteSongPage(full); break;
    case SCR_DEV_TOOLS: drawDevToolsPage(full); break;
    case SCR_SHOW: drawShow(full); break;
    }
}

void goTo(ScreenId s, bool full)
{
    // Leaving the Wi-Fi pages: let the radio go off again.
    auto wifiPage = [](ScreenId p)
    { return p == SCR_WIFI_ON || p == SCR_UPDATE || p == SCR_WIFI_LIST || p == SCR_WIFI_KEYBOARD; };
    if (wifiPage(screen) && !wifiPage(s))
        wifiRelease();
    // Switching between light and dark screens gets a full refresh: show() sees to that.
    // Coming back to the idle clock from another screen: a full refresh, so the
    // face is clean of traces from the screens before (partial updates leave some).
    // The night screen too: at night the screens before it are dark as well,
    // so nothing else would force the full refresh. Not from E4 "För tidigt!",
    // which flips back to the night screen every time she taps.
    bool backToClock = (s == SCR_CLOCK || s == SCR_NIGHT) && screen != SCR_CLOCK && screen != SCR_NIGHT &&
                       screen != SCR_TOO_EARLY;
    screen = s;
    enteredAt = lastInteraction = millis(); // a new screen restarts the idle timer
    drawScreen(full || backToClock);
}

void onTarget(uint8_t id)
{
    if (screen == SCR_SHOW)
        showTarget(id);
    else if (isSetupScreen(screen))
        setupTarget(id);
    else if (isTechScreen(screen))
        techTarget(id);
    else if (screen <= SCR_TOO_EARLY || screen == SCR_ALARMS)
        everydayTarget(id);
    else if (screen == SCR_STOPWATCH || screen == SCR_TIMER || screen == SCR_TIMER_UP)
        timersTarget(id);
    else if (screen == SCR_WEATHER || screen == SCR_WEATHER_DAYS || screen == SCR_AIR ||
             screen == SCR_WEATHER_DAY)
        weatherTarget(id);
    else if (screen >= SCR_MUSIC && screen <= SCR_SONG_DELETE)
        musicTarget(id);
    else
        settingsTarget(id);
}

// True if an alarm is due (see alarmsLook()).
static bool alarmsCheck(int m)
{
    bool changed = false, due = alarmsLook(weekdayNow(), m, &changed);
    if (changed) // one that rings once is off now
        saveSettings();
    return due;
}

bool alarmsCheckedNow()
{
    return nowMinuteOfDay() == alarmsLookedAt();
}

void screensTick()
{
    thereminTick();
    musicTick();
    if (showActive())
    {
        // She's being woken already: another alarm now only counts as rung.
        static unsigned long lastCheck = 0;
        if (millis() - lastCheck >= 5000)
        {
            lastCheck = millis();
            alarmsCheck(nowMinuteOfDay());
        }
        showTick();
        return;
    }
    techTick();
    setupTick();
    timersTick();

    static unsigned long lastPoll = 0;
    if (millis() - lastPoll < 500)
        return;
    lastPoll = millis();

    int m = nowMinuteOfDay();

    // Battery: redraw the clock only when the icon changes.
    if (batteryPoll() && (screen == SCR_CLOCK || screen == SCR_NIGHT))
        drawScreen(false);

    if ((setupDone || setupRehearsing()) && alarmsCheck(m))
    {
        setupRehearsalOver();
        showStart();
        return;
    }

    weatherScreenTick();
    if (weatherTakeChange() && (screen == SCR_CLOCK || screen == SCR_NIGHT) && clockFace == FACE_KOMPIS)
        drawScreen(clockWeather(dayPhase(m)) != shownWeather);

    if (tickleUntil && (long)(millis() - tickleUntil) >= 0)
    {
        tickleUntil = 0;
        if (screen == SCR_CLOCK)
            drawScreen(false); // back to the everyday face
    }

    if (wokenUntil && (long)(millis() - wokenUntil) >= 0)
    {
        wokenUntil = 0;
        if (screen == SCR_NIGHT)
            drawScreen(false); // back to sleep
    }

    unsigned long inScreen = millis() - enteredAt;
    if (screen == SCR_ALARM_CONFIRM && inScreen > 2500)
        goTo(homeScreen());
    else if (screen == SCR_TOO_EARLY && inScreen > 10000)
        goTo(SCR_NIGHT);
    else if (screen != SCR_CLOCK && screen != SCR_NIGHT && screen != SCR_TOO_EARLY &&
             !isSetupScreen(screen) && setupDone && millis() - lastInteraction > (timersShowing() ? 600000 : 120000))
        goTo(homeScreen()); // two idle minutes on any other screen (ten while a stopwatch or timer
                            // is counting on it): back home (not during setup,
                            // whose Wi-Fi list and keyboard would lose their way back to it)

    if (m != lastMinute)
    {
        if (m == 3 * 60)
        {
            wifiConnect(false); // the daily clock sync, at 03:00
            // And the nightly update, if it's on and the alarm isn't within the hour.
            int until;
            bool alarmSoon = (nextAlarm(&until) && until <= 60) || timerMsLeft() != UINT32_MAX;
            if (otaAtNight && !alarmSoon)
                otaRequest(true);
        }
        bool newHour = lastMinute >= 0 && m / 60 != lastMinute / 60;
        lastMinute = m;
        if (screen == SCR_CLOCK || screen == SCR_NIGHT)
        {
            ScreenId home = homeScreen();
            if (home != screen)
                goTo(home, true);
            else
                // A full refresh when dusk or dawn starts or ends (the whole sky changes),
                // and an hourly clean-up of the ghosting unless someone is using the clock.
                drawScreen((screen == SCR_CLOCK && (dayPhase(m) != shownClockPhase ||
                                                    clockWeather(dayPhase(m)) != shownWeather)) ||
                           (newHour && millis() - lastInteraction > 20000));
        }
        else if (!showActive() && invertedAtNight(screen) != (pxOnPanel() ? pxShownNight() : frameIsInverted()))
            drawScreen(false); // night began or ended on another screen: flip it (show() makes it a full refresh)
    }
}

// ---- Shared pieces -----------------------------------------------------------

static void formatTime(char *buf, size_t size, int h, int m)
{
    snprintf(buf, size, "%02d:%02d", h, m);
}

bool nextAlarmText(char *out, size_t size)
{
    const Alarm *a = nextAlarm();
    if (a)
        formatTime(out, size, a->hour, a->minute);
    else
        snprintf(out, size, "%s", tr(S_COMMON_OFF_TILE));
    return a;
}

// The date centred in the top bar (Updates 26, 30: final coordinates, centred on y 62),
// in the smaller size if it would get wider than 380 px.
static void drawDateCentered()
{
    char buf[40];
    snprintf(buf, sizeof(buf), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
             monthShortName(display.rtc.getMonth()));
    capitalizeFirst(buf);
    LayoutOff off;
    display.setFont(&FreeSans18pt8b);
    int16_t baseline = 74; // centred on y 62
    if (textWidth(buf) > 380)
        display.setFont(&FreeSans12pt8b), baseline = 70;
    printCentered(buf, 300, baseline, 376);
}

// The settings button (a hamburger) in the top-left corner, the same size and
// place as every back / close button (Updates 26, 29, 30: final coordinates).
static void drawMenuButton(uint16_t ink = BLACK, uint16_t paper = WHITE)
{
    LayoutOff off;
    const int16_t x = 28, y = 24, w = 80, h = 76;
    fillRoundRectF(x, y, w, h, 16, ink);
    fillRoundRectF(x + 4, y + 4, w - 8, h - 8, 13, paper);
    iconMenu(x + w / 2, y + h / 2, 30, ink);
    addTarget(T_GEAR, x, y, w, h);
}

// Developer mode: a bug takes the battery's place at the top right (the battery
// isn't needed then) and opens the developer tools, always a tap away. A forced
// time of day shows under it.
static void drawDevButton(uint16_t ink, uint16_t)
{
    LayoutOff off;
    iconBug(540, 62, 36, ink);
    if (devPhase >= 0)
    {
        static const char *const PHASES[] = {"dag", "skym", "natt", "gryn"};
        display.setFont(&FreeSans12pt8b);
        display.setTextColor(ink);
        printCentered(PHASES[devPhase], 540, 106, 80);
        display.setTextColor(BLACK);
    }
    addTarget(T_ADV_DEV_TOOLS, 500, 24, 80, 76);
}

// The battery at the top right, centred on y 62 like the buttons (final coordinates).
static void drawTopBattery(uint16_t ink, uint16_t paper)
{
    LayoutOff off;
    drawBatteryIcon(512, 47, batteryIcon(), ink, paper);
}

// The avatar is the alarm button: grinning with the alarm on, asleep with it
// off, with a speech bubble. Tapping anywhere in the bottom band sets the alarm.
// The alarm pill at the bottom of every face but Vifta (Update 39): the bell and
// the time, or a crossed-out bell and "Av". Final coordinates.
static void drawBottomAlarmPill()
{
    LayoutOff off;
    fillRoundRectF(199, 508, 202, 70, 35, BLACK);
    fillRoundRectF(202, 511, 196, 64, 32, WHITE);
    display.setFont(&FreeSansBold24pt8b);
    char t[8];
    if (nextAlarmText(t, sizeof(t)))
    {
        int16_t left = 300 - (34 + textWidth(t)) / 2; // the bell and the time, centred
        iconBell(left + 13, 543, 32, BLACK);
        printLeft(t, left + 34, 560);
    }
    else
    {
        int16_t left = 300 - (40 + textWidth(tr(S_COMMON_OFF_TILE))) / 2; // the bell and "Av", centred
        iconBellOff(left + 18, 543, 36, BLACK);
        printLeft(tr(S_COMMON_OFF_TILE), left + 40, 560);
    }
    addTarget(T_ALARM_CARD, 199, 508, 202, 70);
}

// A filled weather icon in a box of size s (Update 40's chip): sun, cloud,
// cloud with rain, cloud with snow. Final coordinates.
static void iconWeather(WeatherMood m, int16_t cx, int16_t cy, int16_t s, uint16_t c)
{
    if (m == WEATHER_SUN)
    {
        int16_t r = s * 22 / 100;
        display.fillCircle(cx, cy, r, c);
        for (int i = 0; i < 8; i++)
        {
            float a = i * (float)M_PI / 4, r0 = r + s * 0.08f, r1 = s * 0.48f;
            fillThickLine(cx + r0 * cosf(a), cy + r0 * sinf(a), cx + r1 * cosf(a), cy + r1 * sinf(a), 3, c);
        }
        return;
    }
    // The cloud: three puffs on a flat bottom, raised when rain or snow falls from it.
    int16_t cy0 = m == WEATHER_CLOUDS ? cy + s / 10 : cy - s / 8;
    int16_t u = s / 2; // half the box
    display.fillCircle(cx - u * 45 / 100, cy0 + u * 5 / 100, u * 38 / 100, c);
    display.fillCircle(cx + u * 2 / 100, cy0 - u * 20 / 100, u * 52 / 100, c);
    display.fillCircle(cx + u * 52 / 100, cy0 + u * 8 / 100, u * 35 / 100, c);
    fillRoundRectF(cx - u * 80 / 100, cy0, u * 167 / 100, u * 43 / 100, u * 20 / 100, c);
    int16_t below = cy0 + u * 43 / 100 + 4;
    for (int i = 0; i < 3; i++)
    {
        int16_t x = cx - u * 45 / 100 + i * u * 45 / 100;
        if (m == WEATHER_RAIN)
            fillThickLine(x + 2, below, x - 2, below + 7, 3, c);
        else if (m == WEATHER_SNOW)
            display.fillCircle(x, below + 3 + (i % 2) * 2, 3, c);
    }
}

// The temperature chip (Update 40): the weather icon and the degrees, top right
// under the battery. Display only for now (the W1 weather hub isn't designed).
static void drawWeatherChip(WeatherMood m, int temp)
{
    LayoutOff off;
    const int16_t x = 444, y = 150, w = 124, h = 52, icon = 36, gap = 6;
    fillRoundRectF(x, y, w, h, 26, BLACK);
    fillRoundRectF(x + 3, y + 3, w - 6, h - 6, 23, WHITE);
    // The degrees in 16 pt bold, with the degree sign drawn as a ring.
    char t[8];
    snprintf(t, sizeof(t), "%d", temp);
    int16_t inkLeft = 0, textW = bigTextWidth(BigBold16, t, &inkLeft);
    const int16_t ring = 5, cap = 22;
    int16_t total = icon + gap + textW + 3 + 2 * ring;
    int16_t left = x + (w - total) / 2, baseline = y + h / 2 + cap / 2;
    iconWeather(m, left + icon / 2, y + h / 2, icon, BLACK);
    int16_t textX = left + icon + gap;
    bigPrint(BigBold16, t, textX - inkLeft, baseline, BLACK);
    int16_t rx = textX + textW + 3 + ring, ry = baseline - cap + ring;
    display.fillCircle(rx, ry, ring, BLACK);
    display.fillCircle(rx, ry, ring - 2, WHITE);
}

// Kompis (Update 39): the night screen's layout in day colours. The time and
// the date at the top, the character in the middle among sparkles, its face
// following the day (refreshed at dawn, happy by day, tired at dusk). In the
// daytime it follows the weather too (Update 40): cool in the sun, neutral
// under clouds, side-eyeing the rain, star-eyed in the snow, on a weather sky.
static void drawKompis()
{
    {
        LayoutOff off;
        char t[8];
        formatTime(t, sizeof(t), display.rtc.getHour(), display.rtc.getMinute());
        bigPrintCentered(BigBold48, t, 300, 90, BLACK);
        char date[40];
        snprintf(date, sizeof(date), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
                 monthShortName(display.rtc.getMonth()));
        capitalizeFirst(date);
        display.setFont(&FreeSans12pt8b);
        printCentered(date, 300, 120, 300);
    }
    if (shownWeather == WEATHER_NONE) // no sparkles on the weather skies
    {
        iconSparkle(80, 150, 30, BLACK);
        iconSparkle(164, 242, 14, BLACK);
        iconSparkle(524, 205, 20, BLACK);
        iconSparkle(94, 394, 18, BLACK);
        iconSparkle(541, 432, 30, BLACK);
    }
    bool tickled = tickleUntil && (long)(millis() - tickleUntil) < 0;
    ExpressionId face = tickled                            ? EXPR_LAUGH
                        : shownClockPhase == PHASE_DUSK    ? EXPR_TIRED
                        : shownClockPhase == PHASE_DAWN    ? EXPR_REFRESHED
                        : shownWeather == WEATHER_SUN      ? EXPR_COOL
                        : shownWeather == WEATHER_CLOUDS   ? EXPR_NEUTRAL
                        : shownWeather == WEATHER_RAIN     ? EXPR_SUSPICIOUS
                        : shownWeather == WEATHER_SNOW     ? EXPR_EXCITED
                                                           : EXPR_HAPPY;
    drawCharacter(face, 1, 150, 140);
    addTarget(T_KOMPIS_AVATAR, 150, 140, 300, 300);
    if (shownWeather != WEATHER_NONE)
        drawWeatherChip(shownWeather, weatherTemperature());
    if (tickled)
    {
        LayoutOff off;
        drawSpeechBox(372, 128, 196, 68, 3, 392, 220);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_KOMPIS_TICKLE), 470, 170, 180);
    }
}


// Vifta keeps the alarm in a pill under the dial (the head opens it too).
static void drawAlarmPill()
{
    fillRoundRectF(202, 528, 196, 56, 28, BLACK);
    fillRoundRectF(207, 533, 186, 46, 23, WHITE);
    display.setFont(&FreeSansBold24pt8b);
    char t[8];
    if (nextAlarmText(t, sizeof(t)))
    {
        iconBell(242, 556, 32, BLACK);
        printLeft(t, 264, 572);
    }
    else
        printCentered(tr(S_COMMON_OFF), 300, 572);
    addTarget(T_ALARM_CARD, 202, 528, 196, 56);
}

// The dial without its hands: ticks and (optionally) numerals. No outer ring
// (design Update 9), so the face feels less cramped.
void drawDialFace(int16_t cx, int16_t cy, int16_t r, bool numbers)
{
    float k = r / 170.0f;
    for (int i = 0; i < 60; i++)
    {
        bool hourTick = i % 5 == 0;
        if (!numbers && !hourTick)
            continue;
        float a = (i * 6 - 90) * DEG_TO_RAD;
        float r0 = r - (hourTick ? 18 : 10) * k, r1 = r - 2 * k;
        fillThickLine(cx + r0 * cosf(a), cy + r0 * sinf(a), cx + r1 * cosf(a), cy + r1 * sinf(a),
                      (hourTick ? 5 : 2) * max(k, 0.6f), BLACK);
    }
    if (numbers)
    {
        display.setFont(&FreeSans18pt8b);
        for (int n = 1; n <= 12; n++)
        {
            float a = (n * 30 - 90) * DEG_TO_RAD;
            char num[3];
            snprintf(num, sizeof(num), "%d", n);
            printCentered(num, cx + 118 * k * cosf(a), cy + 118 * k * sinf(a) + 12);
        }
    }
}

void drawDialHands(int16_t cx, int16_t cy, int16_t r, int hour, int minute)
{
    float k = r / 170.0f;
    float ha = ((hour % 12 + minute / 60.0f) * 30 - 90) * DEG_TO_RAD, ma = (minute * 6 - 90) * DEG_TO_RAD;
    fillThickLine(cx - 14 * k * cosf(ha), cy - 14 * k * sinf(ha), cx + 90 * k * cosf(ha), cy + 90 * k * sinf(ha),
                  13 * k, BLACK);
    fillThickLine(cx - 18 * k * cosf(ma), cy - 18 * k * sinf(ma), cx + 138 * k * cosf(ma), cy + 138 * k * sinf(ma),
                  7 * k, BLACK);
    gFillCircle(cx, cy, 10 * k, BLACK);
    gFillCircle(cx, cy, 3 * k, WHITE);
}

void drawDial(int16_t cx, int16_t cy, int16_t r, int hour, int minute, bool numbers)
{
    drawDialFace(cx, cy, r, numbers);
    drawDialHands(cx, cy, r, hour, minute);
}

// ---- E1 / E1b: clock -----------------------------------------------------------

void drawClock(bool full)
{
    if (clockFace == FACE_KOMPIS)
    {
        // Kompis v2: the scenery face, in grays (design Update 49).
        shownClockPhase = dayPhase(nowMinuteOfDay());
        shownWeather = clockWeather(shownClockPhase);
        kompis2Draw(full, false, tickleUntil && (long)(millis() - tickleUntil) < 0);
        return;
    }
    display.rtc.getRtcData();
    // Dusk and dawn (Update 31): the face over a dithered sky, 25 % / 12.5 %.
    shownClockPhase = dayPhase(nowMinuteOfDay());
    if (shownClockPhase == PHASE_DUSK)
        fillDither(0, 0, 600, 600, 4);
    else if (shownClockPhase == PHASE_DAWN)
        fillDither(0, 0, 600, 600, 2);
    // Kompis's weather skies (Update 40): white clouds, sun, rain or snow on a dithered sky.
    shownWeather = clockWeather(shownClockPhase);
    drawWeatherSky(shownWeather);
    // Top bar (Updates 26, 30): menu top left, the date (or Kompis's time and
    // date) centred, battery top right (the bug in developer mode).
    drawMenuButton();
    if (devMode)
        drawDevButton(BLACK, WHITE);
    else
        drawTopBattery(BLACK, WHITE);
    if (clockFace == FACE_KOMPIS)
        drawKompis();
    else
    {
        drawDateCentered();
        drawClockFace(clockFace, display.rtc.getHour(), display.rtc.getMinute());
    }
    if (clockFace == FACE_VIFTA)
        drawAlarmPill();
    else
        drawBottomAlarmPill();
    show(full);
}

// ---- E2: set alarm -------------------------------------------------------------

// First-time setup sets the first alarm (every day; the days are in "Ändra alarm"). In a replay
// there may be more, and the one being set can end up after another.
static int setupAlarm = 0;

Alarm &firstAlarm()
{
    if (!alarmCount)
        alarmAdd({7, 0, EVERY_DAY, false});
    if (setupAlarm >= alarmCount)
        setupAlarm = 0;
    return alarms[setupAlarm];
}

// The arrows.
int timeStep = 1;

static bool turnTime(Alarm &a, uint8_t id)
{
    if (id == T_HOUR_UP || id == T_HOUR_DOWN)
        a.hour = (a.hour + (id == T_HOUR_UP ? 1 : 23)) % 24;
    else if (id == T_MIN_UP || id == T_MIN_DOWN)
        a.minute = stepTime(a.minute, id == T_MIN_UP, timeStep, 60);
    else
        return false;
    return true;
}

bool alarmEditTarget(uint8_t id)
{
    Alarm a = firstAlarm();
    if (id == T_ALARM_SWITCH)
        a.on = !a.on;
    else if (!turnTime(a, id))
        return false;
    setupAlarm = alarmChange(setupAlarm, a);
    saveSettings();
    drawScreen(false);
    return true;
}

// ---- A1: the alarms, three to a page --------------------------------------------------------

static const int PER_PAGE = 3;
static int alarmsPage = 0;

void drawAlarmsPage(bool full)
{
    if (!pxBeginPlain())
        return;
    int pages = max(1, (alarmCount + PER_PAGE - 1) / PER_PAGE);
    if (alarmsPage >= pages)
        alarmsPage = pages - 1;
    AlarmRow rows[PER_PAGE];
    int n = 0;
    for (int i = alarmsPage * PER_PAGE; i < alarmCount && n < PER_PAGE; i++, n++)
    {
        formatTime(rows[n].time, sizeof(rows[n].time), alarms[i].hour, alarms[i].minute);
        rows[n].days = alarms[i].days;
        rows[n].on = alarms[i].on;
    }
    char page[8];
    snprintf(page, sizeof(page), "%d/%d", alarmsPage + 1, pages);
    pageAlarms(rows, n, pages > 1 ? page : nullptr, alarmCount < ALARMS_MAX);
    pxShow(full);
}

void openAlarms()
{
    alarmsPage = 0;
    goTo(SCR_ALARMS);
}

void openTab(int tab)
{
    goTo(tab == 0 ? SCR_ALARMS : tab == 1 ? SCR_STOPWATCH : SCR_TIMER);
}

void leaveTabs()
{
    goTo(homeScreen());
}

// ---- A2: one of them ------------------------------------------------------------------------

static Alarm edited;         // what's changed counts from "Klar!"
static int editedIndex = -1; // -1: a new one

static void openEditor(int index)
{
    editedIndex = index;
    edited = index < 0 ? Alarm{7, 0, WEEKDAYS, true} : alarms[index];
    goTo(SCR_SET_ALARM);
}

static void alarmsTarget(uint8_t id)
{
    if (id == T_BACK)
        leaveTabs();
    else if (id >= T_TAB_0 && id <= T_TAB_2)
        openTab(id - T_TAB_0);
    else if (id == T_ALARM_NEW)
        openEditor(-1);
    else if (id >= T_ALARM_ROW_0 && id <= T_ALARM_ROW_2)
        openEditor(alarmsPage * PER_PAGE + id - T_ALARM_ROW_0);
    else
    {
        if (id == T_ALARM_PAGE)
            alarmsPage = (alarmsPage + 1) * PER_PAGE < alarmCount ? alarmsPage + 1 : 0;
        else if (id >= T_ALARM_ONOFF_0 && id <= T_ALARM_ONOFF_2)
        {
            Alarm &a = alarms[alarmsPage * PER_PAGE + id - T_ALARM_ONOFF_0];
            a.on = !a.on;
            saveSettings();
        }
        drawScreen(false);
    }
}

void drawSetAlarm(bool full)
{
    if (!pxBeginPlain())
        return;
    pageEditAlarm(edited.hour, edited.minute, edited.days, editedIndex < 0);
    pxShow(full);
}

static void setAlarmTarget(uint8_t id)
{
    if (id >= T_DAY_0 && id <= T_DAY_6)
        edited.days ^= 1 << (id - T_DAY_0); // none left: it rings once
    else if (id == T_ALARM_DONE)
    {
        edited.on = true;
        int i = editedIndex < 0 ? alarmAdd(edited) : alarmChange(editedIndex, edited);
        alarmsPage = max(0, i) / PER_PAGE;
        saveSettings();
        goTo(SCR_ALARM_CONFIRM);
        return;
    }
    else if (id == T_BACK || id == T_ALARM_DELETE) // (on a new one, that button says "Avbryt")
    {
        if (id == T_ALARM_DELETE && editedIndex >= 0)
        {
            alarmRemove(editedIndex);
            saveSettings();
        }
        goTo(SCR_ALARMS);
        return;
    }
    else if (!turnTime(edited, id))
        return;
    drawScreen(false);
}

// ---- E2c: confirmation -----------------------------------------------------------

// A text plate on a burst: Bold24 if it fits, else 18 pt.
static void burstText(const char *text, int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t fill,
                      uint16_t ink)
{
    drawBurst(cx, cy, rx, ry, fill, ink);
    display.setTextColor(ink);
    display.setFont(&FreeSansBold24pt8b);
    if (textWidth(text) > rx * 2 - 150) // the burst narrows towards its ends
        display.setFont(&FreeSans18pt8b);
    printCentered(text, cx, cy + 13, rx * 2 - 40);
    display.setTextColor(BLACK);
}

void drawAlarmConfirm(bool full)
{
    drawArt2x(ART_FACE_COOL, 0, 0, BLACK); // "JAG KOMMER!": cool
    char t[8], line[48];
    formatTime(t, sizeof(t), edited.hour, edited.minute);
    snprintf(line, sizeof(line), tr(S_ALARM_CONFIRM_SHOUT), t);
    burstText(line, 300, 548, 280, 44, WHITE, BLACK);
    addTarget(T_ANYWHERE, 0, 0, 600, 600);
    show(full);
}

// ---- E3: night -----------------------------------------------------------------

void drawNight(bool full)
{
    if (clockFace == FACE_KOMPIS)
    {
        kompis2Draw(full, true, false); // Kompis v2's night scene
        return;
    }
    fillScreenF(BLACK);
    display.rtc.getRtcData();
    char t[8];
    formatTime(t, sizeof(t), display.rtc.getHour(), display.rtc.getMinute());
    {
        LayoutOff off;
        bigPrintCentered(BigBold48, t, 300, 96, WHITE); // centred on y 62, like the buttons
    }
    display.setTextColor(WHITE);

    // The same top bar as the day clock (Updates 29, 30): menu top left, battery
    // top right, so a grown-up can still change things at bedtime. The moon
    // moves into the sky.
    drawMenuButton(WHITE, BLACK);
    if (devMode)
        drawDevButton(WHITE, BLACK);
    else
        drawTopBattery(WHITE, BLACK);
    {
        LayoutOff off;
        iconMoon(504, 140, 56, WHITE, BLACK);
    }
    iconSparkle(80, 150, 30, WHITE);
    iconSparkle(524, 205, 20, WHITE);
    iconSparkle(94, 394, 18, WHITE);
    iconSparkle(541, 432, 30, WHITE);
    // Asleep - unless someone just waved by the side sensor and the light came
    // up: then she's woken, bleary-eyed.
    drawArt(waveAwake() ? ART_HEAD_SCRUNCH_300 : ART_HEAD_ASLEEP_300, 150, 130, WHITE);

    // The alarm, as an outlined button that opens set-alarm (E2).
    nextAlarmText(t, sizeof(t));
    display.setFont(&FreeSansBold24pt8b);
    int16_t inner = 44 + textWidth(t), left = 300 - inner / 2, pillW = inner + 52;
    fillRoundRectF(left - 26, 514, pillW, 72, 36, WHITE);
    fillRoundRectF(left - 23, 517, pillW - 6, 66, 33, BLACK);
    iconBell(left + 14, 549, 36, WHITE);
    display.setTextColor(WHITE); // the buttons above set it back to black
    printLeft(t, left + 44, 566);
    display.setTextColor(BLACK);
    addTarget(T_ALARM_CARD, left - 26, 514, pillW, 72);

    addTarget(T_ANYWHERE, 0, 0, 600, 600); // after the buttons: they win where they overlap
    show(full);
}

// ---- E4: too early -----------------------------------------------------------------

// Time until the next alarm in whole minutes ("9 tim 26 min").
static void formatTimeLeft(char *out, size_t size, int minutes)
{
    int h = minutes / 60, m = minutes % 60;
    if (h && m)
        snprintf(out, size, tr(S_TIME_LEFT_HM), h, m);
    else if (h)
        snprintf(out, size, tr(S_TIME_LEFT_H), h);
    else
        snprintf(out, size, tr(S_TIME_LEFT_M), m);
}

// A filled ellipse, row by row (GFX has none).
static void fillEllipse(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t color)
{
    if (layoutOn())
    {
        LayoutOff off;
        fillEllipse(lay(cx), lay(cy), layR(rx), layR(ry), color);
        return;
    }
    for (int16_t dy = -ry; dy <= ry; dy++)
    {
        float f = 1.0f - (float)dy * dy / ((float)ry * ry);
        int16_t dx = (int16_t)lroundf(rx * sqrtf(f > 0 ? f : 0));
        gDrawFastHLine(cx - dx, cy + dy, 2 * dx + 1, color);
    }
}

void drawTooEarly(bool full)
{
    fillScreenF(BLACK);
    drawArt(ART_HEAD_SCRUNCH_300, 0, 200, WHITE);

    // Round speech bubble (296,100)-(592,430), its tail pointing at the face.
    fillEllipse(444, 252, 148, 150, WHITE);
    gFillTriangle(336, 340, 392, 386, 318, 424, WHITE);

    // "För tidigt! Tillbaka i säng!", then how long until the alarm.
    display.setFont(&FreeSans18pt8b);
    textLines(tr(S_NIGHT_TOO_EARLY), 444, 192, 36, true);
    int until;
    if (nextAlarm(&until))
    {
        char left[32], line[64];
        formatTimeLeft(left, sizeof(left), until);
        snprintf(line, sizeof(line), tr(S_NIGHT_TIME_LEFT), left);
        textLines(line, 444, 282, 34, true);
    }

    addTarget(T_ANYWHERE, 0, 0, 600, 600);
    show(full);
}

// ---- Taps --------------------------------------------------------------------------

void everydayTarget(uint8_t id)
{
    switch (screen)
    {
    case SCR_CLOCK:
        if (id == T_KOMPIS_AVATAR)
        {
            // A laugh for 3 s. On a special day the next line too, with time to read it.
            bool special = clockFace == FACE_KOMPIS && greetingToday().lines;
            tickleUntil = millis() + (special ? 7000 : 3000);
            if (special)
                greetingNext();
            drawScreen(false);
        }
        else if (id == T_ADV_DEV_TOOLS)
            goTo(SCR_DEV_TOOLS);
        else if (id == T_GEAR)
            goTo(SCR_SETTINGS);
        else if (id == T_ALARM_CARD)
            openAlarms();
        else if (id == T_WEATHER_CARD)
            openWeather();
        break;

    case SCR_ALARMS:
        alarmsTarget(id);
        break;

    case SCR_SET_ALARM:
        setAlarmTarget(id);
        break;

    case SCR_ALARM_CONFIRM:
        goTo(homeScreen());
        break;

    case SCR_NIGHT:
        if (id == T_ADV_DEV_TOOLS)
            goTo(SCR_DEV_TOOLS);
        else if (id == T_GEAR)
            goTo(SCR_SETTINGS);
        else if (id == T_ALARM_CARD)
            openAlarms();
        else if (id == T_WEATHER_CARD)
            openWeather();
        else if (id == T_KOMPIS_AVATAR)
        {
            wokenUntil = millis() + TOUCH_LIGHT_MS;
            drawScreen(false);
        }
        else
            goTo(SCR_TOO_EARLY); // anywhere else: it's too early (the touch light comes on by itself)
        break;

    case SCR_TOO_EARLY:
        goTo(SCR_NIGHT);
        break;

    default:
        break;
    }
}
