// Everyday screens: clock (E1 digital, E1b analog), set alarm (E2, E2c),
// night (E3) and "too early" (E4). Also the screen dispatcher and the
// time-based behaviour every screen shares.

#include "touch_catch.h"
#include "screens.h"
#include "games.h"
#include "greetings.h"
#include "light.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "show_pages.h"
#include "timers.h"
#include "wave.h"
#include "characters.h"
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

static unsigned long tickleUntil = 0; // Kompis laughs for a moment after a tap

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

bool nightColours(ScreenId s)
{
    if (s == SCR_TOO_EARLY || s == SCR_GIFT)
        return true;
    // Not while she's being woken, and never during first-time setup, the Wi-Fi pages it opens included.
    if (!setupDone || s == SCR_SHOW || isSetupScreen(s))
        return false;
    return isNight(nowMinuteOfDay());
}

bool isNight(int m)
{
    return dayPhase(m) == PHASE_NIGHT;
}

ScreenId homeScreen()
{
    if (!setupDone)
        return setupRehearsing() ? SCR_SETUP_LANGUAGE : SCR_GIFT; // first boot, or after a factory reset
    if (nightOverrideUntil && (long)(millis() - nightOverrideUntil) < 0)
        return SCR_CLOCK;
    nightOverrideUntil = 0;
    return isNight(nowMinuteOfDay()) ? SCR_NIGHT : SCR_CLOCK;
}

// The sleeping face at night is awake for as long as the light stays up, if it was a tap on it,
// a hand or the clock being moved that lit it.
static bool faceWoken = false;

bool nightAwake()
{
    return faceWoken && lightIsUp();
}

void nightFaceWake()
{
    faceWoken = true; // nightFaceTick() draws it
}

static void nightFaceTick()
{
    static bool shown = false;
    faceWoken = nightAwake();
    if (faceWoken == shown)
        return;
    shown = faceWoken;
    if (screen == SCR_NIGHT)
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
    TouchCatch keep; // taps while the panel is busy
    drawStartedAt = millis();
    clearTargets();
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(BLACK);
    switch (screen)
    {
    case SCR_CLOCK: drawClock(full); break;
    case SCR_SET_ALARM: drawSetAlarm(full); break;
    case SCR_ALARM_DAYS: drawAlarmDays(full); break;
    case SCR_PICK_DAYS: drawPickDays(full); break;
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
    case SCR_SETUP_DONE:
    case SCR_GIFT:
    case SCR_GIFT_AWAKE: drawSetupPage(full); break;
    case SCR_CHARACTER: drawCharacterPage(full); break;
    case SCR_ALARM_SETTINGS: drawAlarmSettings(full); break;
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
    case SCR_SONG_SETTINGS: drawSongSettings(full); break;
    case SCR_DEV_TOOLS: drawDevToolsPage(full); break;
    case SCR_SHOW: drawShow(full); break;
    case SCR_APPS: drawAppsPage(full); break;
    case SCR_DRESS:
    case SCR_MEMORY:
    case SCR_SOLITAIRE:
    case SCR_BLOCKS:
    case SCR_ASK:
    case SCR_MATHS:
    case SCR_MATHS_PRACTICE:
    case SCR_MATHS_READY:
    case SCR_MATHS_BLITZ:
    case SCR_MATHS_DUEL:
    case SCR_MATHS_END:
    case SCR_MATHS_LEVEL:
    case SCR_MATHS_PRIZES:
    case SCR_BLOCKS_MAP:
    case SCR_GAME_WON: drawGame(full); break;
    }
}

// The weather goes back to where it was opened: the app page or home.
static bool fromApps = false;

void rememberWayBack()
{
    fromApps = screen == SCR_APPS;
}

ScreenId wayBack()
{
    return fromApps ? SCR_APPS : homeScreen();
}

void goTo(ScreenId s, bool full)
{
    // Leaving the Wi-Fi pages: let the radio go off again.
    auto wifiPage = [](ScreenId p)
    { return p == SCR_WIFI_ON || p == SCR_UPDATE || p == SCR_WIFI_LIST || p == SCR_WIFI_KEYBOARD; };
    if (wifiPage(screen) && !wifiPage(s))
        wifiRelease();
    if (gameScreen(screen) && !gameScreen(s))
        gameLeft();
    if (s == SCR_CLOCK || s == SCR_NIGHT)
        fromApps = false;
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
    else if (screen <= SCR_TOO_EARLY || screen == SCR_ALARMS || screen == SCR_ALARM_DAYS || screen == SCR_PICK_DAYS)
        everydayTarget(id);
    else if (screen == SCR_STOPWATCH || screen == SCR_TIMER || screen == SCR_TIMER_UP)
        timersTarget(id);
    else if (screen == SCR_WEATHER || screen == SCR_WEATHER_DAYS || screen == SCR_AIR ||
             screen == SCR_WEATHER_DAY)
        weatherTarget(id);
    else if (screen >= SCR_MUSIC && screen <= SCR_SONG_SETTINGS)
        musicTarget(id);
    else if (screen == SCR_APPS)
        appsTarget(id);
    else if (gameScreen(screen))
        gameTarget(id);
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
    gamesTick();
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

    // The light first: a redraw takes half a second, and would stop it halfway.
    if (lightChanging() && (screen == SCR_CLOCK || screen == SCR_NIGHT))
        return;
    nightFaceTick();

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
    if (weatherTakeChange() && (screen == SCR_CLOCK || screen == SCR_NIGHT))
        drawScreen(false);

    if (tickleUntil && (long)(millis() - tickleUntil) >= 0)
    {
        tickleUntil = 0;
        if (screen == SCR_CLOCK)
            drawScreen(false); // back to the everyday face
    }

    unsigned long inScreen = millis() - enteredAt;
    if (screen == SCR_ALARM_CONFIRM && inScreen > 2500)
        goTo(homeScreen());
    else if (screen == SCR_TOO_EARLY && inScreen > 10000)
        goTo(SCR_NIGHT);
    else if (screen != SCR_CLOCK && screen != SCR_NIGHT && screen != SCR_TOO_EARLY &&
             !isSetupScreen(screen) && setupDone &&
             millis() - lastInteraction > (timersShowing() ? 600000 : gameScreen(screen) ? 300000 : 120000))
        goTo(homeScreen()); // two idle minutes on any other screen (ten while a stopwatch or timer
                            // is counting on it, five in a game): back home (not during setup,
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
        lastMinute = m;
        if (screen == SCR_CLOCK || screen == SCR_NIGHT)
        {
            ScreenId home = homeScreen();
            if (home != screen)
                goTo(home, true);
            else
                drawScreen(false); // (kompis2.cpp knows when it takes a full refresh)
        }
        else if (!showActive() && pxOnPanel() && nightColours(screen) != pxShownNight())
            drawScreen(false); // night began or ended on another screen: its other colours, with a full refresh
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

// ---- E1 / E1b: clock -----------------------------------------------------------

void drawClock(bool full)
{
    kompis2Draw(full, false, tickleUntil && (long)(millis() - tickleUntil) < 0);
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
    if (id == T_ALARM_DAYS)
    {
        goTo(SCR_ALARM_DAYS);
        return;
    }
    if (id == T_ALARM_DONE)
    {
        edited.on = true;
        int i = editedIndex < 0 ? alarmAdd(edited) : alarmChange(editedIndex, edited);
        alarmsPage = max(0, i) / PER_PAGE;
        saveSettings();
        goTo(SCR_ALARM_CONFIRM);
        return;
    }
    else if (id == T_BACK || id == T_ALARM_DELETE)
    {
        if (id == T_ALARM_DELETE)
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

void drawAlarmDays(bool full)
{
    if (!pxBeginPlain())
        return;
    pageAlarmDays(edited.days);
    pxShow(full);
}

void drawPickDays(bool full)
{
    if (!pxBeginPlain())
        return;
    pagePickDays(edited.days);
    pxShow(full);
}

// (What's changed is saved with the alarm's own "Klar!".)
static void alarmDaysTarget(uint8_t id)
{
    if (id == T_DAY_PICK)
    {
        goTo(SCR_PICK_DAYS);
        return;
    }
    if (id == T_DAY_ALL)
        edited.days = EVERY_DAY;
    goTo(SCR_SET_ALARM);
}

static void pickDaysTarget(uint8_t id)
{
    if (id >= T_DAY_0 && id <= T_DAY_6)
    {
        edited.days ^= 1 << (id - T_DAY_0); // none left: it rings once
        drawScreen(false);
    }
    else
        goTo(SCR_SET_ALARM);
}

// ---- E2c: confirmation -----------------------------------------------------------

void drawAlarmConfirm(bool full)
{
    if (!pxBeginScene())
        return;
    char t[8], line[48];
    formatTime(t, sizeof(t), edited.hour, edited.minute);
    snprintf(line, sizeof(line), tr(S_ALARM_CONFIRM_SHOUT), t);
    pageConfirm(character, line);
    pxShow(full);
}

// ---- E3: night -----------------------------------------------------------------

void drawNight(bool full)
{
    kompis2Draw(full, true, false); // the clock's night scene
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

// Adds text's lines ('\n' between them) to lines; room is where they are kept.
static int addLines(char *room, const char **lines, int count)
{
    for (char *line = strtok(room, "\n"); line; line = strtok(nullptr, "\n"))
        lines[count++] = line;
    return count;
}

void drawTooEarly(bool full)
{
    if (!pxBeginScene())
        return;
    // "För tidigt! / Tillbaka i säng!", then how long until the alarm.
    char first[64], second[64], left[32];
    const char *lines[4];
    snprintf(first, sizeof(first), "%s", tr(S_NIGHT_TOO_EARLY));
    int count = addLines(first, lines, 0), until;
    if (nextAlarm(&until))
    {
        formatTimeLeft(left, sizeof(left), until);
        snprintf(second, sizeof(second), tr(S_NIGHT_TIME_LEFT), left);
        count = addLines(second, lines, count);
    }
    pageTooEarly(character, lines, count);
    pxShow(full);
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
            bool special = greetingToday().lines;
            tickleUntil = millis() + (special ? 7000 : 3000);
            if (special)
                greetingNext();
            drawScreen(false);
        }
        else if (id == T_ADV_DEV_TOOLS)
            goTo(SCR_DEV_TOOLS);
        else if (id == T_GEAR)
            goTo(SCR_APPS);
        else if (id == T_ALARM_CARD)
            openAlarms();
        else if (id == T_WEATHER_CARD)
            openWeather();
        break;

    case SCR_ALARMS:
        alarmsTarget(id);
        break;

    case SCR_ALARM_DAYS:
        alarmDaysTarget(id);
        break;
    case SCR_PICK_DAYS:
        pickDaysTarget(id);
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
            goTo(SCR_APPS);
        else if (id == T_ALARM_CARD)
            openAlarms();
        else if (id == T_WEATHER_CARD)
            openWeather();
        else if (id == T_KOMPIS_AVATAR)
            nightFaceWake();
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
