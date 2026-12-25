// System, the grown-up settings behind the System row: the menu (T1), night mode (T3 - T3c),
// Wi-Fi (T4 - T6), updates (T7), location (T8), the clock (T9, T9a), factory reset (T10), light
// (T11, from her own settings), advanced (T12) and the developer tools (D1). They're drawn in pure black and white
// (settings_pages.h). The language page (T2) lives in screens_settings.cpp.

#include "screens.h"
#include "weather.h"
#include "pixel_pages.h"
#include "pixel_panel.h"
#include "settings_pages.h"

#include <time.h>

static OtaState shownOta = OTA_IDLE; // the update state the page last showed
static int shownProgress = -1;
// The network list opened from first-time setup (O2): it returns there, not to T4/T6.
static bool fromSetup = false;

bool isTechScreen(ScreenId s)
{
    return s == SCR_TECH || s == SCR_LIGHT || s == SCR_NIGHT_MODE || s == SCR_WIFI_OFF || s == SCR_WIFI_ON ||
           s == SCR_UPDATE || s == SCR_LOCATION || s == SCR_CLOCK_SET || s == SCR_RESET || s == SCR_NIGHT_START ||
           s == SCR_NIGHT_END || s == SCR_WIFI_LIST || s == SCR_WIFI_KEYBOARD || s == SCR_ADVANCED || s == SCR_DEV_TOOLS;
}

static void resetTick();
static void leaveWifiSetup(bool connected);
static void openWifi();

// ---- T1: the TEKNIK menu ------------------------------------------------------------


// The clock follows Wi-Fi only when that's on and there's a network to use.
static bool clockIsAuto()
{
    return clockAuto && wifiHasCredentials();
}

void drawTechMenu(bool full)
{
    if (!pxBeginPlain())
        return;
    char wifi[40], night[8];
    if (wifiHasCredentials())
        wifiSsid(wifi, sizeof(wifi));
    else
        snprintf(wifi, sizeof(wifi), "%s", tr(S_WIFI_NOT_CONNECTED));
    snprintf(night, sizeof(night), "%02d:%02d", nightStartMinute / 60 % 24, nightStartMinute % 60);
    const PageRow ROWS[] = {
        {IC_WIFI, tr(S_TECH_WIFI), wifi, T_TECH_WIFI, true},
        {IC_CLOCK, tr(S_TECH_CLOCK), tr(clockIsAuto() ? S_TECH_CLOCK_VALUE_AUTO : S_TECH_CLOCK_MANUAL), T_TECH_CLOCK, true},
        {IC_PIN, tr(S_TECH_LOCATION), CITIES[cityIndex].name, T_TECH_LOCATION, true},
        {IC_GLOBE, tr(S_SETTINGS_LANGUAGE), languageName(language), T_TECH_LANGUAGE, true},
        {IC_MOON, tr(S_TECH_NIGHT), night, T_TECH_NIGHT, true},
        {IC_UPDATE, tr(S_TECH_UPDATE), "v" FW_VERSION, T_TECH_UPDATE, true},
        {IC_GEAR, tr(S_TECH_ADVANCED), devMode ? "DEV" : nullptr, T_TECH_ADVANCED, true},
    };
    pageRows(tr(S_SETTINGS_TECH), ROWS, 7, 21);
    pxShow(full);
}

// ---- T3 / T3b / T3c: night mode (design Update 31) ----------------------------------------

// "1 tim", "30 min"... for the dusk and dawn lengths.
static const char *durationText(uint8_t minutes)
{
    switch (minutes)
    {
    case 30: return tr(S_NIGHT_DURATION_30);
    case 60: return tr(S_NIGHT_DURATION_60);
    case 120: return tr(S_NIGHT_DURATION_120);
    default: return tr(S_NIGHT_DURATION_OFF);
    }
}

// Av -> 30 min -> 1 tim -> 2 tim -> Av.
static uint8_t nextDuration(uint8_t minutes)
{
    return minutes == 0 ? 30 : minutes == 30 ? 60 : minutes == 60 ? 120 : 0;
}


void drawNightModePage(bool full)
{
    if (!pxBeginPlain())
        return;
    char dusk[24], dawn[24];
    snprintf(dusk, sizeof(dusk), duskMinutes ? tr(S_NIGHT_DUSK_VALUE) : "%s", durationText(duskMinutes));
    snprintf(dawn, sizeof(dawn), dawnMinutes ? tr(S_NIGHT_DAWN_VALUE) : "%s", durationText(dawnMinutes));
    pageNight({nightStartMinute, nightEndMinute, duskMinutes, dawnMinutes, dusk, dawn});
    pxShow(full);
}

// T3b / T3c: the start or the end of the night, and what happens around it.
void drawNightTimePage(bool full)
{
    if (!pxBeginPlain())
        return;
    bool start = screen == SCR_NIGHT_START;
    uint8_t around = start ? duskMinutes : dawnMinutes;
    Str text = start ? (around == 60 ? S_NIGHT_NOTE_DUSK_HOUR : around ? S_NIGHT_NOTE_DUSK : S_NIGHT_NOTE_NO_DUSK)
                     : (around == 60 ? S_NIGHT_NOTE_DAWN_HOUR : around ? S_NIGHT_NOTE_DAWN : S_NIGHT_NOTE_NO_DAWN);
    char note[64];
    snprintf(note, sizeof(note), tr(text), durationText(around));
    pageNightTime(tr(start ? S_NIGHT_START : S_NIGHT_END), start ? nightStartMinute : nightEndMinute, note);
    pxShow(full);
}

// ---- T11: the sunrise light, the auto light and the wave ----------------------------------------

void drawLightPage(bool full)
{
    if (!pxBeginPlain())
        return;
    pageLight(autoLight, waveLight);
    pxShow(full);
}

// ---- T8: location --------------------------------------------------------------------------

static uint32_t shownCities = 0; // which answers the page shows

void drawLocationPage(bool full)
{
    weatherCitiesFreshen(15UL * 60 * 1000);
    shownCities = weatherCitiesVersion() + weatherVersion();
    if (!pxBeginPlain())
        return;
    CityRow rows[CITY_COUNT];
    for (int k = 0; k < CITY_COUNT; k++)
    {
        CityRow &r = rows[k];
        CityWeather w;
        r.name = CITIES[k].name;
        bool known = weatherInCity(k, &w);
        r.icon = known ? weatherIcon(w.cond, w.night) : -1;
        if (known)
            snprintf(r.temperature, sizeof(r.temperature), "%d°", w.temperature);
        else
            strcpy(r.temperature, "-°");
    }
    pageCities(rows, CITY_COUNT, cityIndex);
    pxShow(full);
}

// ---- T9 / T9a: the clock ---------------------------------------------------------------------

static struct
{
    int day, month, year, hour, minute;
} edit;
static int shownClockMinute = -1;
static bool shownScanning = false; // the network list was drawn while still looking

static int daysInMonth(int year, int month)
{
    static const int DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return month == 2 && leap ? 29 : DAYS[month - 1];
}

static bool clockEdited = false;

void clockEditBegin()
{
    clockEdited = false;
    display.rtc.getRtcData();
    edit.day = display.rtc.getDay();
    edit.month = constrain((int)display.rtc.getMonth(), 1, 12);
    edit.year = constrain((int)display.rtc.getYear(), 2024, 2099);
    edit.hour = display.rtc.getHour();
    edit.minute = display.rtc.getMinute();
    edit.day = constrain(edit.day, 1, daysInMonth(edit.year, edit.month));
}

bool clockEditTarget(uint8_t id)
{
    bool up = id >= T_SET_UP_0 && id <= T_SET_UP_4;
    if (!up && !(id >= T_SET_DOWN_0 && id <= T_SET_DOWN_4))
        return false;
    int col = up ? id - T_SET_UP_0 : id - T_SET_DOWN_0, d = up ? 1 : -1;
    auto wrap = [](int v, int lo, int hi) { return v < lo ? hi : v > hi ? lo : v; };
    switch (col)
    {
    case 0: edit.day = wrap(edit.day + d, 1, daysInMonth(edit.year, edit.month)); break;
    case 1: edit.month = wrap(edit.month + d, 1, 12); break;
    case 2: edit.year = wrap(edit.year + d, 2024, 2099); break;
    case 3: edit.hour = wrap(edit.hour + d, 0, 23); break;
    default: edit.minute = wrap(edit.minute + d, 0, 59); break;
    }
    edit.day = min(edit.day, daysInMonth(edit.year, edit.month));
    clockEdited = true;
    drawScreen(false);
    return true;
}

void clockEditSave()
{
    display.rtc.setTime(edit.hour, edit.minute, 0);
    display.rtc.setDate(dayOfWeek(edit.year, edit.month, edit.day), edit.day, edit.month, edit.year);
    Serial.printf("Clock set by hand: %04d-%02d-%02d %02d:%02d\n", edit.year, edit.month, edit.day, edit.hour,
                  edit.minute);
}

void clockEditValues(char value[5][8])
{
    if (!edit.month)
        clockEditBegin(); // opened without clockEditBegin() (serial G)
    snprintf(value[0], 8, "%d", edit.day);
    snprintf(value[1], 8, "%s", monthShortName(edit.month));
    snprintf(value[2], 8, "%d", edit.year);
    snprintf(value[3], 8, "%02d", edit.hour);
    snprintf(value[4], 8, "%02d", edit.minute);
}

void drawClockSetPage(bool full)
{
    if (!pxBeginPlain())
        return;
    ClockPage p = {};
    char date[48], when[40], synced[64];
    p.hasWifi = wifiHasCredentials();
    p.automatic = clockIsAuto();
    if (p.automatic)
    {
        display.rtc.getRtcData();
        p.hour = display.rtc.getHour(), p.minute = display.rtc.getMinute();
        shownClockMinute = p.hour * 60 + p.minute;
        snprintf(date, sizeof(date), "%s %d %s %d", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
                 monthShortName(display.rtc.getMonth()), display.rtc.getYear());
        capitalizeFirst(date);
        formatLastSync(when, sizeof(when));
        snprintf(synced, sizeof(synced), tr(wifiLastSync() ? S_CLOCKSET_SYNCED : S_CLOCKSET_NOT_SYNCED), when);
        p.date = date, p.synced = synced;
    }
    else
        clockEditValues(p.value);
    pageClock(p);
    pxShow(full);
}

// ---- T10: factory reset -----------------------------------------------------------------------

static const unsigned long RESET_HOLD_MS = 3000;
static unsigned long resetHoldStart = 0, resetDrawnAt = 0;
static bool resetGift = false; // opened by "Slå in som present"

// Hold for 3 s; the bar fills while the finger stays down.
void drawResetPage(bool full)
{
    if (!pxBeginPlain())
        return;
    pageReset(resetHoldStart ? min(millis() - resetHoldStart, RESET_HOLD_MS) / (float)RESET_HOLD_MS : 0, resetGift);
    resetDrawnAt = millis();
    pxShow(full);
}

static void resetTick()
{
    if (screen != SCR_RESET)
        resetHoldStart = 0; // an alarm or the timer came in between: the next hold starts from nothing
    if (!resetHoldStart)
        return;
    unsigned long held = millis() - resetHoldStart;
    lastInteraction = millis();
    if (!touchIsDown())
    {
        resetHoldStart = 0; // let go: start over
        drawScreen(false);
    }
    else if (held >= RESET_HOLD_MS)
    {
        drawScreen(false); // the full bar
        factoryReset(resetGift);
    }
    else if (millis() - resetDrawnAt > 350)
        drawScreen(false);
}

// ---- T4: Wi-Fi, not connected ------------------------------------------------------------

void drawWifiOffPage(bool full)
{
    if (!pxBeginPlain())
        return;
    pageWifiOff(tr(wifiState() == WIFI_CONNECTING ? S_WIFI_CONNECTING
                   : wifiLastAttemptFailed()      ? S_WIFI_FAILED
                                                  : S_WIFI_NOT_CONNECTED));
    pxShow(full);
}

// ---- T6: Wi-Fi, connected -------------------------------------------------------------------

void formatLastSync(char *out, size_t size)
{
    uint32_t sync = wifiLastSync();
    if (!sync)
    {
        snprintf(out, size, "%s", tr(S_WIFI_NEVER));
        return;
    }
    time_t t = sync;
    struct tm when;
    localtime_r(&t, &when);
    display.rtc.getRtcData();
    struct tm today = {};
    today.tm_year = display.rtc.getYear() - 1900;
    today.tm_mon = display.rtc.getMonth() - 1;
    today.tm_mday = display.rtc.getDay();
    struct tm syncDay = when;
    syncDay.tm_hour = syncDay.tm_min = syncDay.tm_sec = 0;
    long days = lround(difftime(mktime(&today), mktime(&syncDay)) / 86400.0);
    if (days == 0)
        snprintf(out, size, "%s %02d:%02d", tr(S_WIFI_TODAY), when.tm_hour, when.tm_min);
    else if (days == 1)
        snprintf(out, size, "%s %02d:%02d", tr(S_WIFI_YESTERDAY), when.tm_hour, when.tm_min);
    else
        snprintf(out, size, "%d %s %02d:%02d", when.tm_mday, monthShortName(when.tm_mon + 1), when.tm_hour,
                 when.tm_min);
}

void drawWifiOnPage(bool full)
{
    if (!pxBeginPlain())
        return;
    WifiState st = wifiState();
    char ssid[40], when[40], synced[56];
    wifiSsid(ssid, sizeof(ssid));
    formatLastSync(when, sizeof(when));
    snprintf(synced, sizeof(synced), tr(S_WIFI_LAST_SYNC), when);
    pageWifiOn(tr(st == WIFI_CONNECTED                               ? S_WIFI_CONNECTED
                  : st == WIFI_CONNECTING                            ? S_WIFI_CONNECTING
                  : wifiLastAttemptFailed()                          ? S_WIFI_FAILED
                                                                     : S_WIFI_CONNECTED),
               ssid, st == WIFI_CONNECTED ? wifiBars() : -1, synced);
    pxShow(full);
}

// ---- T7: updates over Wi-Fi (ota.cpp) -------------------------------------------------------

// While installing: the bar at once, as it can take seconds to connect, and then every 5 %.
static void updateProgress(int percent)
{
    if (screen == SCR_UPDATE && (otaState() != shownOta || percent / 5 != shownProgress / 5))
        drawScreen(false);
}

void drawUpdatePage(bool full)
{
    if (!pxBeginPlain())
        return;
    OtaState st = otaState();
    shownOta = st;
    shownProgress = otaProgress();
    char heading[64], text[96], install[40];
    snprintf(heading, sizeof(heading), "%s",
             tr(st == OTA_WAITING_WIFI || st == OTA_CHECKING ? S_UPDATE_CHECKING
                : st == OTA_UP_TO_DATE                       ? S_UPDATE_UP_TO_DATE
                : st == OTA_RESTARTING                       ? S_UPDATE_RESTARTING
                : st == OTA_FAILED                           ? S_UPDATE_FAILED
                                                             : S_UPDATE_AVAILABLE));
    snprintf(text, sizeof(text), tr(S_UPDATE_CURRENT), FW_VERSION);
    if (st == OTA_IDLE) // only which version it is
        strcpy(heading, text), text[0] = 0;
    else if (st == OTA_FAILED)
        snprintf(text, sizeof(text), "%s", otaError());
    else if (st == OTA_AVAILABLE || st == OTA_INSTALLING || st == OTA_RESTARTING)
        snprintf(text, sizeof(text), tr(S_UPDATE_VERSIONS), FW_VERSION, otaNewVersion());
    snprintf(install, sizeof(install), tr(S_UPDATE_INSTALL), otaNewVersion());

    // The button: check, or install what the check found. Not while it's busy.
    bool installing = st == OTA_INSTALLING || st == OTA_RESTARTING;
    UpdatePage p = {heading, text};
    p.percent = st == OTA_RESTARTING ? 100 : installing ? otaProgress() : -1;
    p.atNight = otaAtNight;
    if (installing)
        p.note = tr(S_UPDATE_DONT_UNPLUG);
    else if (st != OTA_WAITING_WIFI && st != OTA_CHECKING)
    {
        p.button = st == OTA_AVAILABLE ? install : tr(S_UPDATE_CHECK);
        p.buttonId = st == OTA_AVAILABLE ? T_UPDATE_INSTALL : T_UPDATE_CHECK;
    }
    pageUpdate(p);
    pxShow(full);
}

// ---- T5b / T5c: typing the network in on the clock (the fallback) ---------------------------

static char typedSsid[33];
static char typed[64];           // the password, or a song's name
static uint8_t keyLayer = 0;     // 0 small letters, 1 capitals, 2 digits and symbols
static bool connectTried = false; // "Anslut" was pressed: show how it went

enum KeyKind : uint8_t
{
    KEY_CHAR,
    KEY_CAPS,
    KEY_BACK,
    KEY_SYMBOLS,
    KEY_SPACE,
    KEY_CONNECT,
};

struct Key
{
    const char *text; // what it types (KEY_CHAR), UTF-8
    uint8_t halfUnits; // width, in half key widths
    KeyKind kind;
};

static const Key ROW_LOWER[4][12] = {
    {{"q", 2}, {"w", 2}, {"e", 2}, {"r", 2}, {"t", 2}, {"y", 2}, {"u", 2}, {"i", 2}, {"o", 2}, {"p", 2}, {"å", 2}},
    {{"a", 2}, {"s", 2}, {"d", 2}, {"f", 2}, {"g", 2}, {"h", 2}, {"j", 2}, {"k", 2}, {"l", 2}, {"ö", 2}, {"ä", 2}},
    {{"ABC", 3, KEY_CAPS}, {"z", 2}, {"x", 2}, {"c", 2}, {"v", 2}, {"b", 2}, {"n", 2}, {"m", 2}, {"<", 3, KEY_BACK}},
    {{"123", 4, KEY_SYMBOLS}, {" ", 10, KEY_SPACE}, {".", 2}, {"", 6, KEY_CONNECT}},
};
static const Key ROW_UPPER[4][12] = {
    {{"Q", 2}, {"W", 2}, {"E", 2}, {"R", 2}, {"T", 2}, {"Y", 2}, {"U", 2}, {"I", 2}, {"O", 2}, {"P", 2}, {"Å", 2}},
    {{"A", 2}, {"S", 2}, {"D", 2}, {"F", 2}, {"G", 2}, {"H", 2}, {"J", 2}, {"K", 2}, {"L", 2}, {"Ö", 2}, {"Ä", 2}},
    {{"abc", 3, KEY_CAPS}, {"Z", 2}, {"X", 2}, {"C", 2}, {"V", 2}, {"B", 2}, {"N", 2}, {"M", 2}, {"<", 3, KEY_BACK}},
    {{"123", 4, KEY_SYMBOLS}, {" ", 10, KEY_SPACE}, {".", 2}, {"", 6, KEY_CONNECT}},
};
static const Key ROW_SYMBOLS[4][12] = {
    {{"1", 2}, {"2", 2}, {"3", 2}, {"4", 2}, {"5", 2}, {"6", 2}, {"7", 2}, {"8", 2}, {"9", 2}, {"0", 2}, {"-", 2}},
    {{"!", 2}, {"@", 2}, {"#", 2}, {"$", 2}, {"%", 2}, {"&", 2}, {"*", 2}, {"(", 2}, {")", 2}, {"_", 2}, {"+", 2}},
    {{"abc", 3, KEY_SYMBOLS}, {"=", 2}, {"/", 2}, {"?", 2}, {":", 2}, {";", 2}, {",", 2}, {"'", 2}, {"\"", 2}, {"<", 3, KEY_BACK}},
    {{"abc", 4, KEY_SYMBOLS}, {" ", 10, KEY_SPACE}, {".", 2}, {"", 6, KEY_CONNECT}},
};

static const Key (*keyRows())[12]
{
    return keyLayer == 2 ? ROW_SYMBOLS : keyLayer == 1 ? ROW_UPPER : ROW_LOWER;
}

// The key a target id stands for (rows of up to 12, numbered row by row).
static const Key *keyFor(uint8_t id)
{
    int k = id - T_KEY_0, row = k / 12, col = k % 12;
    if (k < 0 || row >= 4)
        return nullptr;
    const Key &key = keyRows()[row][col];
    return key.halfUnits ? &key : nullptr;
}

// Wi-Fi is set up on the clock itself (T5b, T5c): pick a network the clock can see,
// type its password. (There used to be a phone setup too, through a QR code and the
// clock's own access point; it was removed, Update 45.)
// The list shows straight away; if nothing's been found yet it says it's looking, and the
// scan (started here, or already on O2 or T4) fills it in when it's done.
static void openWifiList()
{
    if (wifiScannedCount() == 0)
        wifiScanStart();
    goTo(SCR_WIFI_LIST);
}

// First-time setup's steps, when the network is picked from there: its Wi-Fi step.
static PxSteps steps()
{
    PxSteps s = {0, 0};
    if (fromSetup)
        setupSteps(2, &s.at, &s.count), s.at++; // this one too
    return s;
}

void drawWifiListPage(bool full)
{
    if (!pxBeginPlain())
        return;
    const char *names[NET_ROWS]; // the strongest
    int n = min(wifiScannedCount(), NET_ROWS);
    for (int i = 0; i < n; i++)
        names[i] = wifiScannedName(i);
    shownScanning = wifiScanning();
    pageWifiList(names, n, shownScanning, steps());
    pxShow(full);
}

// The keys as they are now; done: what the last one says.
static void keyboardKeys(KeyboardPage &p, const char *done)
{
    const Key(*rows)[12] = keyRows();
    auto key = [&](int row, int col) {
        const Key &k = rows[row][col];
        PageKey p = {k.text, IC_BACKSPACE, (uint8_t)(T_KEY_0 + row * 12 + col), k.kind == KEY_BACK};
        if (k.kind == KEY_BACK)
            p.text = nullptr;
        else if (k.kind == KEY_CAPS)
            p.text = nullptr, p.icon = IC_SHIFT;
        else if (k.kind == KEY_SPACE)
            p.text = tr(S_KEY_SPACE);
        else if (k.kind == KEY_CONNECT)
            p.text = done;
        return p;
    };
    for (int row = 0; row < 2; row++)
        for (int col = 0; col < 11; col++)
            p.rows[row][col] = key(row, col);
    p.shift = key(2, 0);
    for (int col = 1; rows[2][col].kind == KEY_CHAR; col++)
        p.letters[p.letterCount++] = key(2, col);
    p.erase = key(2, p.letterCount + 1);
    p.layer = key(3, 0), p.space = key(3, 1), p.dot = key(3, 2), p.connect = key(3, 3);
}

// Not one more letter fits, not even a wide one: the letters' keys are off then.
static bool typedFull()
{
    if (screen != SCR_SONG_NAME)
        return strlen(typed) + 2 >= sizeof(typed); // (some letters take two)
    char more[sizeof(typed) + 2];
    snprintf(more, sizeof(more), "%sÖ", typed);
    if (!songNameFits(more))
        return true;
    snprintf(more, sizeof(more), "%sW", typed);
    return !songNameFits(more);
}

void drawWifiKeyboardPage(bool full)
{
    if (!pxBeginPlain())
        return;
    char heading[80];
    WifiState st = wifiState();
    if (connectTried && st == WIFI_CONNECTING)
        snprintf(heading, sizeof(heading), "%s", tr(S_WIFI_CONNECTING));
    else if (connectTried && st == WIFI_IDLE && wifiLastAttemptFailed())
        snprintf(heading, sizeof(heading), "%s", tr(S_WIFI_WRONG_PASSWORD));
    else
        snprintf(heading, sizeof(heading), tr(S_WIFI_PASSWORD_FOR), typedSsid);

    KeyboardPage p = {heading, typed};
    p.full = typedFull();
    keyboardKeys(p, tr(S_WIFI_CONNECT_BUTTON));
    p.steps = steps();
    pageKeyboard(p);
    pxShow(full);
}

bool keyboardTypes(uint8_t id)
{
    const Key *k = screen == SCR_WIFI_KEYBOARD || screen == SCR_SONG_NAME ? keyFor(id) : nullptr;
    return k && k->kind != KEY_SYMBOLS && k->kind != KEY_CONNECT;
}

static void keyboardTap(uint8_t id)
{
    const Key *k = keyFor(id);
    if (!k)
        return;
    size_t len = strlen(typed);
    switch (k->kind)
    {
    case KEY_CHAR:
    case KEY_SPACE:
    {
        if (typedFull())
            break;
        strcat(typed, k->kind == KEY_SPACE ? " " : k->text);
        if (screen == SCR_SONG_NAME && !len && keyLayer == 1)
            keyLayer = 0; // a capital to begin with
        break;
    }
    case KEY_BACK:
        while (len > 0)
        {
            len--;
            bool lead = (typed[len] & 0xC0) != 0x80;
            typed[len] = 0;
            if (lead)
                break;
        }
        break;
    case KEY_CAPS:
        keyLayer = keyLayer == 1 ? 0 : 1;
        break;
    case KEY_SYMBOLS:
        keyLayer = keyLayer == 2 ? 0 : 2;
        break;
    case KEY_CONNECT:
        if (screen == SCR_SONG_NAME)
        {
            songRenamed(typed);
            return;
        }
        connectTried = true;
        wifiUseNetwork(typedSsid, typed);
        break;
    }
    drawScreen(false);
}

void openNameKeyboard(const char *name)
{
    snprintf(typed, sizeof(typed), "%s", name);
    keyLayer = typed[0] ? 0 : 1;
    goTo(SCR_SONG_NAME);
}

void drawNameKeyboardPage(bool full)
{
    if (!pxBeginPlain())
        return;
    const bool noRoom = typedFull();
    KeyboardPage p = {tr(noRoom ? S_MUSIC_NAME_FULL : S_MUSIC_NAME_HEADING), typed};
    p.full = noRoom;
    keyboardKeys(p, tr(S_COMMON_DONE));
    p.title = tr(S_MUSIC_RENAME);
    pageKeyboard(p);
    pxShow(full);
}

void nameKeyboardTap(uint8_t id)
{
    keyboardTap(id);
}

// The simulator has no wifi.cpp: without its own versions, there's nothing to list.
__attribute__((weak)) int wifiScannedCount() { return 0; }
__attribute__((weak)) const char *wifiScannedName(int) { return ""; }
__attribute__((weak)) void wifiScanStart() {}
__attribute__((weak)) bool wifiScanning() { return false; }
__attribute__((weak)) void wifiUseNetwork(const char *, const char *) {}

// ---- Avancerat and the developer tools -------------------------------------------------------

void drawAdvancedPage(bool full)
{
    if (!pxBeginPlain())
        return;
    const PageRow ROWS[] = {
        {IC_RESET, tr(S_TECH_RESET), nullptr, T_TECH_RESET, true},
        // On: a DEV button on the home screen opens the developer tools.
        {IC_BUG, tr(S_DEV_MODE), nullptr, T_ADV_DEV_MODE, false, true, devMode},
    };
    pageRows(tr(S_TECH_ADVANCED), ROWS, 2, 30);
    pxShow(full);
}

static const char *phaseName(int8_t p)
{
    static const Str NAMES[] = {S_DEV_PHASE_DAY, S_DEV_PHASE_DUSK, S_DEV_PHASE_NIGHT, S_DEV_PHASE_DAWN};
    return p < 0 ? tr(S_DEV_PHASE_AUTO) : tr(NAMES[p]);
}

static const char *weatherName(int8_t w)
{
    static const Str NAMES[COND_COUNT] = {S_DEV_WEATHER_NONE,  S_DEV_WEATHER_SUN,  S_DEV_WEATHER_PARTLY,
                                          S_DEV_WEATHER_CLOUDS, S_DEV_WEATHER_FOG,  S_DEV_WEATHER_RAIN,
                                          S_DEV_WEATHER_SNOW,   S_DEV_WEATHER_THUNDER, S_DEV_WEATHER_WIND};
    return w < 0 ? tr(S_DEV_WEATHER_REAL) : tr(NAMES[w]);
}


void drawDevToolsPage(bool full)
{
    if (!pxBeginPlain())
        return;
    const PageRow ROWS[] = {
        {IC_FACE, tr(S_DEV_RUN_SETUP), nullptr, T_DEV_RUN_SETUP, true},
        {IC_MOON, tr(S_DEV_PHASE), phaseName(devPhase), T_DEV_PHASE, false},
        {IC_BELL, tr(S_DEV_START_ALARM), nullptr, T_DEV_START_ALARM, true},
        {IC_SPEAKER, tr(S_DEV_TESTS), nullptr, T_DEV_TESTS, true},
        {IC_SUN, tr(S_DEV_WEATHER), weatherName(devWeather), T_DEV_WEATHER, false},
        {IC_NOTE, tr(S_DEV_THEREMIN), nullptr, T_DEV_THEREMIN, true},
        {IC_PRESENT, tr(S_GIFT_PACK), nullptr, T_DEV_GIFT, true},
    };
    pageRows(tr(S_DEV_TITLE), ROWS, 7, 21);
    pxShow(full);
}

// ---- Navigation and taps -----------------------------------------------------------------------

static void openWifi()
{
    if (wifiHasCredentials())
    {
        goTo(SCR_WIFI_ON);
        wifiConnect(true); // live status while the page is open
    }
    else
    {
        goTo(SCR_WIFI_OFF);
        if (wifiScannedCount() == 0)
            wifiScanStart(); // in the background, so "connect" finds the list ready
    }
}

// First-time setup's Wi-Fi (O2 "JA!"): pick the network and type its password on
// the clock (T5b, T5c), no phone. Connected, it goes on to the city (O3); back
// goes to the Wi-Fi question.
void openWifiListFromSetup()
{
    fromSetup = true;
    openWifiList();
}

// Leaving the network list: back to where it was opened from.
static void leaveWifiSetup(bool connected)
{
    if (fromSetup)
    {
        fromSetup = false;
        goTo(connected ? SCR_SETUP_LOCATION : SCR_SETUP_WIFI);
    }
    else if (connected)
        goTo(SCR_WIFI_ON);
    else
        openWifi();
}

void techTick()
{
    if (screen == SCR_UPDATE && otaState() != shownOta)
        drawScreen(false); // the update moved on: checking, found, failed...
    resetTick();
    if (screen == SCR_LOCATION && weatherCitiesVersion() + weatherVersion() != shownCities)
        drawScreen(false);
    if (screen == SCR_CLOCK_SET && clockIsAuto() && nowMinuteOfDay() != shownClockMinute)
        drawScreen(false); // T9a shows the running time
    if (screen == SCR_WIFI_LIST && shownScanning && !wifiScanning())
        drawScreen(false); // the scan is done: the networks it found
    if (!wifiTakeChange() || !(isTechScreen(screen) || screen == SCR_SETUP_WIFI))
        return;
    WifiState st = wifiState();
    if (screen == SCR_WIFI_KEYBOARD && connectTried && st == WIFI_CONNECTED)
    {
        // It worked. In first-time setup the city still has to be picked (no phone page).
        connectTried = false;
        if (fromSetup)
        {
            fromSetup = false;
            wifiRelease();
            goTo(SCR_SETUP_LOCATION);
        }
        else
            goTo(SCR_WIFI_ON);
        return;
    }
    if (screen == SCR_WIFI_OFF && st == WIFI_CONNECTED)
        goTo(SCR_WIFI_ON);
    else
        drawScreen(false);
}

void techTarget(uint8_t id)
{
    if (id == T_BACK)
    {
        if (screen == SCR_TECH || screen == SCR_LIGHT)
            goTo(SCR_SETTINGS);
        else if (screen == SCR_NIGHT_START || screen == SCR_NIGHT_END)
            goTo(SCR_NIGHT_MODE);
        else if (screen == SCR_WIFI_KEYBOARD)
            goTo(SCR_WIFI_LIST);
        else if (screen == SCR_RESET)
            goTo(resetGift ? SCR_DEV_TOOLS : SCR_ADVANCED);
        else if (screen == SCR_DEV_TOOLS)
            goTo(homeScreen()); // they're opened from the home screen's DEV button
        else if (screen == SCR_WIFI_LIST)
            leaveWifiSetup(false); // back to the Wi-Fi question (setup) or the Wi-Fi page
        else
            goTo(SCR_TECH);
        return;
    }
    switch (screen)
    {
    case SCR_TECH:
        if (id == T_TECH_WIFI)
            openWifi();
        else if (id == T_TECH_CLOCK)
        {
            clockEditBegin();
            goTo(SCR_CLOCK_SET);
        }
        else if (id == T_TECH_LOCATION)
            goTo(SCR_LOCATION);
        else if (id == T_TECH_ADVANCED)
            goTo(SCR_ADVANCED);
        else if (id == T_TECH_LANGUAGE)
            goTo(SCR_LANGUAGE);
        else if (id == T_TECH_NIGHT)
            goTo(SCR_NIGHT_MODE);
        else if (id == T_TECH_UPDATE)
        {
            goTo(SCR_UPDATE);
            wifiConnect(true);
        }
        break;

    case SCR_LIGHT:
        if (id == T_LIGHT_AUTO)
            autoLight = !autoLight;
        else if (id == T_LIGHT_WAVE)
            waveLight = !waveLight;
        saveSettings();
        drawScreen(false);
        break;

    case SCR_ADVANCED:
        if (id == T_TECH_RESET)
        {
            resetGift = false;
            goTo(SCR_RESET);
        }
        else if (id == T_ADV_DEV_MODE)
        {
            devMode = !devMode;
            if (!devMode)
                devPhase = devWeather = -1; // back to the real time of day and weather
            saveSettings();
            drawScreen(false);
        }
        break;

    case SCR_DEV_TOOLS:
        if (id == T_DEV_RUN_SETUP)
        {
            // The first-time setup as after a reset, but nothing is erased: it ends on the clock.
            setupDone = false;
            setupRehearse(); // with the Wi-Fi step, even though a network is saved
            goTo(SCR_SETUP_LANGUAGE);
        }
        else if (id == T_DEV_PHASE)
        {
            devPhase = devPhase >= PHASE_DAWN ? -1 : devPhase + 1; // auto, day, dusk, night, dawn
            forgetWokeUp(); // so a forced night shows as night
            drawScreen(false);
        }
        else if (id == T_DEV_START_ALARM)
            showStart();
        else if (id == T_DEV_TESTS)
            goTo(SCR_TESTS);
        else if (id == T_DEV_THEREMIN)
            openTheremin(screen);
        else if (id == T_DEV_GIFT)
        {
            resetGift = true;
            goTo(SCR_RESET);
        }
        else if (id == T_DEV_WEATHER)
        {
            devWeather = devWeather >= COND_COUNT - 1 ? -1 : devWeather + 1; // auto, then each WeatherCond
            drawScreen(false);
        }
        break;

    case SCR_NIGHT_MODE:
        if (id == T_NIGHT_START_ROW)
            goTo(SCR_NIGHT_START);
        else if (id == T_NIGHT_END_ROW)
            goTo(SCR_NIGHT_END);
        else if (id == T_DUSK_ROW || id == T_DAWN_ROW)
        {
            uint8_t &d = id == T_DUSK_ROW ? duskMinutes : dawnMinutes;
            d = nextDuration(d); // a tap cycles Av, 30 min, 1 tim, 2 tim
            saveSettings();
            drawScreen(false);
        }
        break;

    case SCR_NIGHT_START:
    case SCR_NIGHT_END:
    {
        uint16_t &t = screen == SCR_NIGHT_START ? nightStartMinute : nightEndMinute;
        if (id == T_HOUR_UP || id == T_HOUR_DOWN)
            t = (t + (id == T_HOUR_UP ? 60 : 1380)) % 1440;
        else if (id == T_MIN_UP || id == T_MIN_DOWN)
            t = t / 60 * 60 + (t % 60 / 5 * 5 + (id == T_MIN_UP ? 5 : 55)) % 60; // steps of 5
        else if (id == T_ALARM_DONE)
        {
            goTo(SCR_NIGHT_MODE);
            break;
        }
        else
            break;
        saveSettings();
        drawScreen(false);
        break;
    }

    case SCR_WIFI_OFF:
        if (id == T_WIFI_CONNECT)
            openWifiList();
        break;

    case SCR_WIFI_LIST:
        if (id == T_NET_RESCAN)
        {
            wifiScanStart();
            drawScreen(false); // "looking", until the scan is done
        }
        else if (id >= T_NET_0 && id <= T_NET_LAST && id - T_NET_0 < wifiScannedCount())
        {
            snprintf(typedSsid, sizeof(typedSsid), "%s", wifiScannedName(id - T_NET_0));
            typed[0] = 0;
            keyLayer = 0;
            connectTried = false;
            goTo(SCR_WIFI_KEYBOARD);
        }
        break;

    case SCR_WIFI_KEYBOARD:
        keyboardTap(id);
        break;

    case SCR_LOCATION:
        if (id >= T_CITY_0 && id < T_CITY_0 + CITY_COUNT)
        {
            setCity(id - T_CITY_0);
            saveSettings();
            drawScreen(false);
        }
        break;

    case SCR_CLOCK_SET:
        if (id == T_CLOCK_AUTO)
        {
            if (!wifiHasCredentials())
            {
                goTo(SCR_WIFI_OFF);
                break;
            }
            clockAuto = !clockAuto;
            saveSettings();
            if (clockAuto)
                wifiConnect(false); // sync now
            else
                clockEditBegin(); // start from the time it shows
            drawScreen(false);
        }
        else if (id == T_ALARM_DONE)
        {
            if (!clockIsAuto() && clockEdited) // (just looking would set it back by the seconds)
                clockEditSave();
            goTo(SCR_TECH);
        }
        else
            clockEditTarget(id);
        break;

    case SCR_RESET:
        if (id == T_RESET_HOLD)
        {
            resetHoldStart = millis();
            drawScreen(false);
        }
        else if (id == T_RESET_CANCEL)
            goTo(SCR_ADVANCED);
        break;

    case SCR_WIFI_ON:
        if (id == T_WIFI_CHANGE)
            openWifiList();
        else if (id == T_WIFI_FORGET)
        {
            wifiForget();
            goTo(SCR_WIFI_OFF);
        }
        break;

    case SCR_UPDATE:
        if (id == T_UPDATE_AUTO)
        {
            otaAtNight = !otaAtNight;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_UPDATE_CHECK)
        {
            otaOnProgress = updateProgress;
            otaRequest(false);
            drawScreen(false);
        }
        else if (id == T_UPDATE_INSTALL)
        {
            // It takes minutes, and ends with a restart: not with an alarm about to ring.
            int until;
            if (nextAlarm(&until) && until <= 10)
            {
                static const Step NOT_NOW[] = {{640, 45}};
                audioPlay(NOT_NOW, 1, false);
                Serial.println("Update: not now, an alarm rings soon");
                drawScreen(false);
                return;
            }
            otaOnProgress = updateProgress;
            pxPressed = 0; // the button goes at once: the panel mustn't stay powered for as long as this takes
            otaInstall(); // blocks while downloading; the bar redraws as it goes
            drawScreen(false);
        }
        break;

    default:
        break;
    }
}
