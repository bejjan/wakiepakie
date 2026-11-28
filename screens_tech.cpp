// TEKNIK, the grown-up settings behind the Teknik tile: the menu (T1), night
// mode (T3/T3b), Wi-Fi (T4-T6), updates (T7), location (T8), the clock
// (T9/T9a) and factory reset (T10). The language page (T2) lives in
// screens_settings.cpp; first-time setup (screens_setup.cpp) reuses several of
// these pieces.

#include "screens.h"
#include "qr_wifi_setup.h"

#include <time.h>

static OtaState shownOta = OTA_IDLE; // the update state the page last showed
static int shownProgress = -1;
// Wi-Fi setup started from first-time setup (O2): it returns there, not to T4/T6.
static bool fromSetup = false;

bool isTechScreen(ScreenId s)
{
    return s == SCR_TECH || s == SCR_NIGHT_MODE || s == SCR_WIFI_OFF || s == SCR_WIFI_SETUP || s == SCR_WIFI_ON ||
           s == SCR_UPDATE || s == SCR_LOCATION || s == SCR_CLOCK_SET || s == SCR_RESET;
}

static void resetTick();
static void openWifi();

// ---- T1: the TEKNIK menu ------------------------------------------------------------

static void iconWifiRow(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconWifi(cx, cy, s, c); }
static void iconMoonRow(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconMoon(cx, cy, s, c, WHITE); }

// One menu row; value nullptr: no pill.
static void techRow(int k, void (*icon)(int16_t, int16_t, int16_t, uint16_t), Str label, const char *value, uint8_t id)
{
    int16_t y = 102 + 70 * k;
    drawPanel(24, y, 544, 58, false, 6);
    icon(58, y + 29, 30, BLACK);
    display.setFont(&FreeSans18pt8b);
    printLeft(tr(label), 90, y + 40);
    if (value)
    {
        display.setFont(&FreeSans12pt8b);
        char v[40];
        fitText(value, v, sizeof(v), 190);
        int16_t pw = textWidth(v) + 28;
        drawPill(520 - pw, y + 12, pw, 34, v);
    }
    display.setFont(&FreeSans18pt8b);
    printLeft(">", 534, y + 40);
    addTarget(id, 24, y, 544, 58);
}

// The clock follows Wi-Fi only when that's on and there's a network to use.
static bool clockIsAuto()
{
    return clockAuto && wifiHasCredentials();
}

void drawTechMenu(bool full)
{
    titleBar(tr(S_TECH_TITLE));

    char wifi[40], night[24], version[16];
    if (wifiHasCredentials())
        wifiSsid(wifi, sizeof(wifi));
    else
        snprintf(wifi, sizeof(wifi), "%s", tr(S_WIFI_NOT_CONNECTED));
    if (nightMode == NIGHT_SUN)
        snprintf(night, sizeof(night), "%s", tr(S_TECH_NIGHT_VALUE_SUN));
    else
    {
        char t[8];
        snprintf(t, sizeof(t), "%02d:%02d", nightStartMinute / 60, nightStartMinute % 60);
        snprintf(night, sizeof(night), tr(S_TECH_NIGHT_VALUE), t);
    }
    snprintf(version, sizeof(version), "v%s", FW_VERSION);

    techRow(0, iconWifiRow, S_TECH_WIFI, wifi, T_TECH_WIFI);
    techRow(1, iconClock, S_TECH_CLOCK, tr(clockIsAuto() ? S_TECH_CLOCK_VALUE_AUTO : S_TECH_CLOCK_MANUAL),
            T_TECH_CLOCK);
    techRow(2, iconGlobe, S_TECH_LOCATION, CITIES[cityIndex].name, T_TECH_LOCATION);
    techRow(3, iconGlobe, S_SETTINGS_LANGUAGE, languageName(language), T_TECH_LANGUAGE);
    techRow(4, iconMoonRow, S_TECH_NIGHT, night, T_TECH_NIGHT);
    techRow(5, iconDownload, S_TECH_UPDATE, version, T_TECH_UPDATE);
    techRow(6, iconReset, S_TECH_RESET, nullptr, T_TECH_RESET);
    show(full);
}

// ---- T3 / T3b: night mode -------------------------------------------------------------

static void timeText(char *out, size_t size, int minuteOfDay)
{
    snprintf(out, size, "%02d:%02d", minuteOfDay / 60 % 24, minuteOfDay % 60);
}

static void sunsetIcon(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconSunEvent(cx, cy, s, false, c); }

void drawNightModePage(bool full)
{
    drawStripes(0, 0, 600, 600, 26, 2, BLACK);
    titleBar(tr(S_NIGHT_TITLE));
    bool sun = nightMode == NIGHT_SUN;

    if (sun)
    {
        // Two tall mode cards: the chosen one has the check badge.
        drawPanel(24, 110, 264, 150, true);
        iconSunEvent(70, 148, 40, false, BLACK);
        iconSunEvent(242, 148, 40, true, BLACK);
        display.setFont(&FreeSans18pt8b);
        printCentered(tr(S_NIGHT_MODE_SUN), 156, 213, 240);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_NIGHT_MODE_SUN_SUB), 156, 242, 240);
        addTarget(T_NIGHT_SUN, 24, 110, 264, 150);

        drawPanel(312, 110, 264, 150);
        iconClock(444, 148, 40, BLACK);
        display.setFont(&FreeSans18pt8b);
        printCentered(tr(S_NIGHT_MODE_CUSTOM), 444, 213, 240);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_NIGHT_MODE_CUSTOM_SUB), 444, 242, 240);
        addTarget(T_NIGHT_CUSTOM, 312, 110, 264, 150);

        // Today's times at the chosen place.
        drawPanel(24, 292, 552, 170);
        SunTimes st = todaysSun();
        int start = 0, end = 0;
        bool hasNight = nightWindow(&start, &end);
        char from[8], to[8], line[96];
        if (st.hasRise && st.hasSet)
            timeText(from, sizeof(from), st.setMinute), timeText(to, sizeof(to), st.riseMinute);
        else if (hasNight)
            timeText(from, sizeof(from), start), timeText(to, sizeof(to), end);
        else
            snprintf(from, sizeof(from), "--:--"), snprintf(to, sizeof(to), "--:--");
        iconSunEvent(75, 340, 44, false, BLACK);
        display.setFont(&FreeSansBold24pt8b);
        printLeft(from, 114, 358);
        iconSunEvent(352, 340, 44, true, BLACK);
        printLeft(to, 390, 358);

        display.setFont(&FreeSans12pt8b);
        printLeft(tr(S_NIGHT_SUN_EXPLAIN), 48, 405);
        if (!hasNight)
            snprintf(line, sizeof(line), tr(S_NIGHT_NO_NIGHT), CITIES[cityIndex].name);
        else if (!st.hasRise)
            snprintf(line, sizeof(line), tr(S_NIGHT_POLAR), CITIES[cityIndex].name);
        else
        {
            // The night ends at sunrise, or at the alarm if that comes first.
            timeText(from, sizeof(from), start);
            timeText(to, sizeof(to), end);
            snprintf(line, sizeof(line), tr(S_NIGHT_TODAY), CITIES[cityIndex].name, from, to);
        }
        printLeft(line, 48, 432);
    }
    else
    {
        // Compact mode cards, then the start time.
        drawPanel(24, 110, 264, 64);
        iconSunEvent(60, 142, 34, false, BLACK);
        display.setFont(&FreeSans18pt8b);
        printLeft(tr(S_NIGHT_MODE_SUN), 94, 154);
        addTarget(T_NIGHT_SUN, 24, 110, 264, 64);
        drawPanel(312, 110, 264, 64, true);
        iconClock(348, 142, 32, BLACK);
        printLeft(tr(S_NIGHT_MODE_CUSTOM), 382, 154);
        addTarget(T_NIGHT_CUSTOM, 312, 110, 264, 64);

        drawNumberCard(24, 200, 262, nightStartMinute / 60);
        drawNumberCard(340, 200, 262, nightStartMinute % 60);
        display.fillRoundRect(288, 300, 26, 26, 7, BLACK);
        display.fillRoundRect(288, 350, 26, 26, 7, BLACK);
        addTarget(T_HOUR_UP, 24, 200, 236, 120, true);
        addTarget(T_HOUR_DOWN, 24, 342, 236, 120, true);
        addTarget(T_MIN_UP, 340, 200, 236, 120, true);
        addTarget(T_MIN_DOWN, 340, 342, 236, 120, true);

        drawPanel(24, 488, 270, 84, false, 6);
        iconMoon(58, 526, 30, BLACK, WHITE);
        display.setFont(&FreeSans12pt8b);
        textLines(tr(S_NIGHT_ENDS_AT_ALARM), 86, 522, 26, false);
    }
    drawDoneButton(T_ALARM_DONE);
    show(full);
}

// ---- T8: location --------------------------------------------------------------------------

void drawCityRows(int16_t y0, int16_t pitch, int16_t h)
{
    display.rtc.getRtcData();
    int year = display.rtc.getYear(), month = display.rtc.getMonth(), day = display.rtc.getDay();
    for (int k = 0; k < CITY_COUNT; k++)
    {
        int16_t y = y0 + pitch * k;
        bool chosen = k == cityIndex;
        uint16_t ink = chosen ? WHITE : BLACK;
        if (chosen)
        {
            display.fillRoundRect(30, y + 6, 544, h, 12, BLACK); // shadow
            display.fillRoundRect(24, y, 544, h, 12, BLACK);
        }
        else
            drawPanel(24, y, 544, h, false, 6);
        display.setFont(&FreeSans18pt8b);
        display.setTextColor(ink);
        int16_t base = y + h / 2 + 9;
        printLeft(CITIES[k].name, 44, base);

        SunTimes st = sunTimes(year, month, day, CITIES[k].latitude, CITIES[k].longitude);
        char times[24];
        if (st.hasRise && st.hasSet)
            snprintf(times, sizeof(times), "%02d:%02d-%02d:%02d", st.riseMinute / 60, st.riseMinute % 60,
                     st.setMinute / 60, st.setMinute % 60);
        else
            snprintf(times, sizeof(times), st.alwaysUp ? "00:00-24:00" : "--:--");
        iconSun(390, y + h / 2, 28, ink);
        display.setFont(&FreeSans12pt8b);
        printLeft(times, 414, base - 1);
        display.setTextColor(BLACK);
        addTarget(T_CITY_0 + k, 24, y, 544, h);
    }
}

void drawLocationPage(bool full)
{
    titleBar(tr(S_LOCATION_TITLE));
    drawCityRows(100, 64, 52);
    display.drawRoundRect(24, 552, 552, 36, 8, BLACK);
    display.drawRoundRect(25, 553, 550, 34, 7, BLACK);
    display.setFont(&FreeSans12pt8b);
    const char *tz = tr(S_LOCATION_TIMEZONE);
    if (textWidth(tz) > 524)
        tz = tr(S_LOCATION_TIMEZONE_SHORT);
    printLeft(tz, 40, 578);
    show(full);
}

// ---- T9 / T9a: the clock ---------------------------------------------------------------------

static struct
{
    int day, month, year, hour, minute;
} edit;
static int shownClockMinute = -1;

static int daysInMonth(int year, int month)
{
    static const int DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    return month == 2 && leap ? 29 : DAYS[month - 1];
}

void clockEditBegin()
{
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

void drawClockColumns(int16_t labelY, int16_t colY, int16_t colH)
{
    if (!edit.month)
        clockEditBegin(); // opened without clockEditBegin() (serial G)
    static const Str LABELS[5] = {S_CLOCKSET_COL_DAY, S_CLOCKSET_COL_MONTH, S_CLOCKSET_COL_YEAR, S_CLOCKSET_COL_HOUR,
                                  S_CLOCKSET_COL_MINUTE};
    for (int k = 0; k < 5; k++)
    {
        int16_t x = 24 + 112 * k;
        drawPanel(x, labelY - 6, 104, 34, false, 4);
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(LABELS[k]), x + 52, labelY + 19, 96);

        drawPanel(x, colY, 104, colH, false, 6);
        display.fillRoundRect(x + 10, colY + 10, 84, 56, 12, BLACK);
        iconChevron(x + 52, colY + 38, 38, true, WHITE);
        display.fillRoundRect(x + 10, colY + colH - 66, 84, 56, 12, BLACK);
        iconChevron(x + 52, colY + colH - 38, 38, false, WHITE);

        char v[8];
        int value[5] = {edit.day, edit.month, edit.year, edit.hour, edit.minute};
        if (k == 1)
            snprintf(v, sizeof(v), "%s", monthShortName(edit.month));
        else
            snprintf(v, sizeof(v), k == 0 || k == 2 ? "%d" : "%02d", value[k]);
        display.setFont(&FreeSansBold24pt8b);
        if (textWidth(v) > 92)
            display.setFont(&FreeSans18pt8b);
        printCentered(v, x + 52, colY + colH / 2 + 14, 100);

        addTarget(T_SET_UP_0 + k, x, colY, 104, colH / 2, true);
        addTarget(T_SET_DOWN_0 + k, x, colY + colH / 2, 104, colH - colH / 2, true);
    }
}

// The full-width KLAR! (T9).
static void wideDoneButton(uint8_t id)
{
    display.fillRoundRect(32, 478, 552, 106, 18, BLACK); // shadow
    display.fillRoundRect(24, 470, 552, 106, 18, BLACK);
    display.drawRoundRect(26, 472, 548, 102, 16, WHITE);
    display.setFont(&FreeSansBold24pt8b);
    const char *label = tr(S_ALARM_DONE_BUTTON);
    int16_t total = 66 + textWidth(label), left = 300 - total / 2;
    iconCheck(left + 22, 522, 44, WHITE);
    display.setTextColor(WHITE);
    printLeft(label, left + 66, 539);
    display.setTextColor(BLACK);
    addTarget(id, 24, 470, 552, 106);
}

static void autoSwitch(bool on)
{
    // PÅ: black with the knob on the right; AV: outlined with the knob on the left.
    display.setFont(&FreeSans12pt8b);
    display.fillRoundRect(454, 116, 104, 40, 20, BLACK);
    if (on)
    {
        display.setTextColor(WHITE);
        printLeft(tr(S_COMMON_ON), 468, 144);
        display.setTextColor(BLACK);
        display.fillCircle(536, 136, 15, WHITE);
    }
    else
    {
        display.fillRoundRect(457, 119, 98, 34, 17, WHITE);
        display.fillCircle(476, 136, 15, BLACK);
        printLeft(tr(S_COMMON_OFF), 502, 144);
    }
}

void drawClockSetPage(bool full)
{
    drawStripes(0, 0, 600, 600, 26, 2, BLACK);
    titleBar(tr(S_CLOCKSET_TITLE));
    bool hasWifi = wifiHasCredentials(), automatic = clockIsAuto();

    drawPanel(24, 104, 552, 64, false, 6);
    if (hasWifi)
    {
        iconWifi(60, 136, 30, BLACK);
        display.setFont(&FreeSans18pt8b);
        printLeft(tr(S_CLOCKSET_AUTO_WIFI), 92, 148);
        autoSwitch(automatic);
        addTarget(T_CLOCK_AUTO, 24, 104, 552, 64);
    }
    else
    {
        // No network: the switch can't be used. Hatched, and a tap opens Wi-Fi setup.
        drawStripes(28, 108, 544, 56, 12, 2, BLACK);
        display.setFont(&FreeSans18pt8b);
        const char *label = tr(S_CLOCKSET_NO_WIFI);
        int16_t w = 56 + textWidth(label);
        display.fillRoundRect(40, 116, w + 20, 40, 12, WHITE);
        iconWifi(68, 136, 28, BLACK, true);
        printLeft(label, 96, 148);
        display.fillRoundRect(526, 116, 36, 40, 12, WHITE);
        printLeft(">", 536, 148);
        addTarget(T_CLOCK_AUTO, 24, 104, 552, 64);
    }

    if (automatic)
    {
        drawPanel(24, 192, 552, 244);
        display.rtc.getRtcData();
        int h = display.rtc.getHour(), m = display.rtc.getMinute();
        shownClockMinute = h * 60 + m;
        char hh[4], mm[4];
        snprintf(hh, sizeof(hh), "%02d", h);
        snprintf(mm, sizeof(mm), "%02d", m);
        // BigCardDigits has no colon: two squares between the halves.
        int16_t hhLeft, mmLeft, hhW = bigTextWidth(BigCardDigits, hh, &hhLeft);
        bigTextWidth(BigCardDigits, mm, &mmLeft);
        bigPrint(BigCardDigits, hh, 300 - 26 - hhW - hhLeft, 312, BLACK);
        bigPrint(BigCardDigits, mm, 300 + 26 - mmLeft, 312, BLACK);
        display.fillRoundRect(291, 242, 18, 18, 5, BLACK);
        display.fillRoundRect(291, 284, 18, 18, 5, BLACK);

        char date[48];
        snprintf(date, sizeof(date), "%s %d %s %d", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
                 monthName(display.rtc.getMonth()), display.rtc.getYear());
        capitalizeFirst(date);
        display.setFont(&FreeSans18pt8b);
        printCentered(date, 300, 366, 520);

        char when[40], line[64];
        if (wifiLastSync())
        {
            formatLastSync(when, sizeof(when));
            snprintf(line, sizeof(line), tr(S_CLOCKSET_SYNCED), when);
        }
        else
            snprintf(line, sizeof(line), "%s", tr(S_CLOCKSET_NOT_SYNCED));
        display.setFont(&FreeSans12pt8b);
        printCentered(line, 300, 408, 520);
    }
    else
        drawClockColumns(184, 224, 230);

    wideDoneButton(T_ALARM_DONE);
    show(full);
}

// ---- T10: factory reset -----------------------------------------------------------------------

static const unsigned long RESET_HOLD_MS = 3000;
static unsigned long resetHoldStart = 0, resetDrawnAt = 0;

void drawResetPage(bool full)
{
    titleBar(tr(S_RESET_TITLE));
    drawPanel(24, 112, 552, 196);
    display.setFont(&FreeSansBold24pt8b);
    printLeft(tr(S_RESET_WARNING_TITLE), 48, 166);
    display.setFont(&FreeSans12pt8b);
    textWrapped(tr(S_RESET_WARNING), 48, 206, 500, 29, 3);

    // Hold for 3 s; the bar fills while the finger stays down.
    display.fillRoundRect(36, 353, 544, 98, 16, BLACK); // shadow
    display.fillRoundRect(28, 345, 544, 98, 16, BLACK);
    display.drawRoundRect(30, 347, 540, 94, 14, WHITE);
    display.setFont(&FreeSans18pt8b);
    display.setTextColor(WHITE);
    printCentered(tr(S_RESET_HOLD), 300, 390, 500);
    display.setTextColor(BLACK);
    display.fillRoundRect(68, 408, 464, 22, 11, WHITE);
    display.fillRoundRect(71, 411, 458, 16, 8, BLACK);
    if (resetHoldStart)
    {
        unsigned long held = min(millis() - resetHoldStart, RESET_HOLD_MS);
        int16_t w = 458 * held / RESET_HOLD_MS;
        if (w >= 16)
            display.fillRoundRect(71, 411, w, 16, 8, WHITE);
    }
    resetDrawnAt = millis();
    addTarget(T_RESET_HOLD, 28, 345, 544, 98);

    outlinedButton(24, 486, 552, 86, nullptr, tr(S_RESET_CANCEL), T_RESET_CANCEL);
    show(full);
}

static void resetTick()
{
    if (screen != SCR_RESET || !resetHoldStart)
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
        factoryReset();
    }
    else if (millis() - resetDrawnAt > 350)
        drawScreen(false);
}

// ---- T4: Wi-Fi, not connected ------------------------------------------------------------

static void statusPanel(bool crossed, const char *title)
{
    drawPanel(24, 118, 544, 222);
    iconWifi(95, 184, 80, BLACK, crossed);
    display.setFont(&FreeSansBold24pt8b);
    printLeft(title, 164, 190);
}

// T4's status panel and "connect with your phone" button (also O2).
void drawWifiOffBody()
{
    Str title = wifiState() == WIFI_CONNECTING ? S_WIFI_CONNECTING
                : wifiLastAttemptFailed()      ? S_WIFI_FAILED
                                               : S_WIFI_NOT_CONNECTED;
    statusPanel(true, tr(title));
    display.setFont(&FreeSans12pt8b);
    textWrapped(tr(S_WIFI_WHY), 164, 230, 380, 28, 3);

    display.fillRoundRect(24, 384, 552, 96, 18, BLACK);
    display.setFont(&FreeSansBold24pt8b);
    const char *label = tr(S_WIFI_CONNECT_PHONE);
    if (52 + textWidth(label) > 500)
        display.setFont(&FreeSans18pt8b);
    int16_t total = 52 + textWidth(label), left = 300 - total / 2;
    iconPhone(left + 16, 432, 44, WHITE);
    display.setTextColor(WHITE);
    printLeft(label, left + 52, 448);
    display.setTextColor(BLACK);
    addTarget(T_WIFI_CONNECT, 24, 384, 552, 96);
}

void drawWifiOffPage(bool full)
{
    titleBar(tr(S_WIFI_TITLE));
    drawWifiOffBody();
    display.setFont(&FreeSans12pt8b);
    printCentered(tr(S_WIFI_OFFLINE_OK), 300, 540);
    show(full);
}

// ---- T5: setup with the phone --------------------------------------------------------------

void outlinedButton(int16_t x, int16_t y, int16_t w, int16_t h, void (*icon)(int16_t, int16_t, int16_t, uint16_t),
                           const char *label, uint8_t id)
{
    display.fillRoundRect(x, y, w, h, 18, BLACK);
    display.fillRoundRect(x + 4, y + 4, w - 8, h - 8, 15, WHITE);
    display.setFont(&FreeSans18pt8b); // one font for all of these, so neighbours match
    int16_t total = (icon ? 48 : 0) + textWidth(label), left = x + (w - total) / 2;
    if (icon)
        icon(left + 16, y + h / 2, 38, BLACK);
    printLeft(label, left + (icon ? 48 : 0), y + h / 2 + 12);
    addTarget(id, x, y, w, h);
}

static void iconWifiCrossed(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconWifi(cx, cy, s, c, true); }

void drawWifiSetupPage(bool full)
{
    titleBar(tr(S_WIFI_TITLE));
    drawPanel(24, 108, 544, 376);

    // The QR code joins the phone to the clock's setup network.
    display.drawBitmap(56, 128, qr_wifi_setup, QR_WIFI_SETUP_SIZE, QR_WIFI_SETUP_SIZE, BLACK);
    display.setFont(&FreeSans12pt8b);
    printCentered(WIFI_SETUP_SSID, 56 + QR_WIFI_SETUP_SIZE / 2, 330);

    static const Str steps[3] = {S_WIFI_STEP1, S_WIFI_STEP2, S_WIFI_STEP3};
    for (int i = 0; i < 3; i++)
    {
        int16_t y = 150 + i * 70;
        display.fillCircle(279, y, 16, BLACK);
        char n[2] = {(char)('1' + i), 0};
        display.setTextColor(WHITE);
        display.setFont(&FreeSans12pt8b);
        printCentered(n, 279, y + 8);
        display.setTextColor(BLACK);
        display.setFont(&FreeSans12pt8b);
        textWrapped(tr(steps[i]), 306, y + 6, 246, 26, 2);
    }

    char fallback[128];
    snprintf(fallback, sizeof(fallback), tr(S_WIFI_NO_CAMERA), WIFI_SETUP_SSID, WIFI_SETUP_IP);
    display.setFont(&FreeSans12pt8b);
    textWrapped(fallback, 44, 392, 440, 26, 2);
    iconPhone(522, 412, 44, BLACK);

    display.setFont(&FreeSans18pt8b);
    printLeft(tr(wifiState() == WIFI_CONNECTING ? S_WIFI_CONNECTING : S_WIFI_WAITING), 24, 548);
    outlinedButton(400, 500, 176, 76, nullptr, tr(S_WIFI_CANCEL), T_WIFI_CANCEL);
    show(full);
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
    titleBar(tr(S_WIFI_TITLE));
    WifiState st = wifiState();
    bool up = st == WIFI_CONNECTED;
    Str title = up ? S_WIFI_CONNECTED : st == WIFI_CONNECTING ? S_WIFI_CONNECTING
                                      : wifiLastAttemptFailed() ? S_WIFI_FAILED
                                                                : S_WIFI_CONNECTED;
    statusPanel(false, tr(title));
    if (title == S_WIFI_CONNECTED)
    {
        display.setFont(&FreeSansBold24pt8b);
        iconCheck(164 + textWidth(tr(title)) + 26, 176, 30, BLACK);
    }

    char ssid[40];
    wifiSsid(ssid, sizeof(ssid));
    display.setFont(&FreeSans18pt8b);
    char fitted[40];
    fitText(ssid, fitted, sizeof(fitted), 280);
    printLeft(fitted, 164, 228);

    // Signal bars.
    int bars = wifiBars();
    for (int i = 0; i < 4; i++)
    {
        int16_t h = 8 + i * 7, x = 466 + i * 13;
        if (i < bars)
            display.fillRect(x, 234 - h, 9, h, BLACK);
        else
            display.drawRect(x, 234 - h, 9, h, BLACK);
    }

    display.setFont(&FreeSans12pt8b);
    printLeft(tr(S_WIFI_TIME_AUTO), 164, 272);
    char when[40], line[56];
    formatLastSync(when, sizeof(when));
    snprintf(line, sizeof(line), tr(S_WIFI_LAST_SYNC), when);
    printLeft(line, 164, 302);

    outlinedButton(24, 384, 266, 82, iconPhone, tr(S_WIFI_CHANGE), T_WIFI_CHANGE);
    outlinedButton(310, 384, 266, 82, iconWifiCrossed, tr(S_WIFI_FORGET), T_WIFI_FORGET);

    char ip[24];
    wifiIp(ip, sizeof(ip));
    if (ip[0])
    {
        snprintf(line, sizeof(line), "IP %s", ip);
        display.setFont(&FreeSans12pt8b);
        printCentered(line, 300, 538);
    }
    show(full);
}

// ---- T7: updates over Wi-Fi (ota.cpp) -------------------------------------------------------

// While installing, redraw the progress bar every 10 %.
static void updateProgress(int percent)
{
    if (screen == SCR_UPDATE && (percent / 10 != shownProgress / 10 || percent == 100))
        drawScreen(false);
}

void drawUpdatePage(bool full)
{
    titleBar(tr(S_UPDATE_TITLE));
    drawPanel(24, 110, 544, 240);
    iconDownload(80, 170, 54, BLACK);

    OtaState st = otaState();
    shownOta = st;
    shownProgress = otaProgress();
    char heading[64], sub[96];
    snprintf(sub, sizeof(sub), tr(S_UPDATE_CURRENT), FW_VERSION);
    switch (st)
    {
    case OTA_WAITING_WIFI:
    case OTA_CHECKING:
        snprintf(heading, sizeof(heading), "%s", tr(S_UPDATE_CHECKING));
        break;
    case OTA_UP_TO_DATE:
        snprintf(heading, sizeof(heading), "%s", tr(S_UPDATE_UP_TO_DATE));
        break;
    case OTA_AVAILABLE:
    case OTA_INSTALLING:
        snprintf(heading, sizeof(heading), "%s", tr(S_UPDATE_AVAILABLE));
        snprintf(sub, sizeof(sub), tr(S_UPDATE_VERSIONS), FW_VERSION, otaNewVersion());
        break;
    case OTA_RESTARTING:
        snprintf(heading, sizeof(heading), "%s", tr(S_UPDATE_RESTARTING));
        snprintf(sub, sizeof(sub), tr(S_UPDATE_VERSIONS), FW_VERSION, otaNewVersion());
        break;
    case OTA_FAILED:
        snprintf(heading, sizeof(heading), "%s", tr(S_UPDATE_FAILED));
        snprintf(sub, sizeof(sub), "%s", otaError());
        break;
    default:
        snprintf(heading, sizeof(heading), tr(S_UPDATE_CURRENT), FW_VERSION);
        sub[0] = 0;
        break;
    }
    display.setFont(&FreeSansBold24pt8b);
    if (textWidth(heading) > 410)
        display.setFont(&FreeSans18pt8b);
    printLeft(heading, 132, 176);
    display.setFont(&FreeSans12pt8b);
    textWrapped(sub, 132, 214, 410, 26, 2);

    if (st == OTA_INSTALLING || st == OTA_RESTARTING)
    {
        // Progress bar.
        int pct = st == OTA_RESTARTING ? 100 : otaProgress();
        display.fillRoundRect(44, 238, 504, 40, 20, BLACK);
        display.fillRoundRect(48, 242, 496, 32, 16, WHITE);
        if (pct > 0)
            display.fillRoundRect(48, 242, max(32, 496 * pct / 100), 32, 16, BLACK);
        char line[40];
        snprintf(line, sizeof(line), tr(S_UPDATE_INSTALLING), pct);
        display.setFont(&FreeSans12pt8b);
        printLeft(line, 44, 312);
        const char *unplug = tr(S_UPDATE_DONT_UNPLUG);
        printLeft(unplug, 548 - textWidth(unplug), 312);
    }

    drawPanel(24, 384, 544, 66, false, 6);
    iconMoon(60, 417, 30, BLACK, WHITE);
    display.setFont(&FreeSans12pt8b);
    printLeft(tr(S_UPDATE_AUTO_NIGHT), 92, 425);
    drawPill(478, 399, 76, 36, tr(otaAtNight ? S_COMMON_ON : S_COMMON_OFF), otaAtNight);
    addTarget(T_UPDATE_AUTO, 24, 384, 544, 66);

    // The main button: check, or install what the check found. Hidden while busy.
    bool busy = st == OTA_WAITING_WIFI || st == OTA_CHECKING || st == OTA_INSTALLING || st == OTA_RESTARTING;
    if (!busy)
    {
        if (st == OTA_AVAILABLE)
        {
            char label[40];
            snprintf(label, sizeof(label), tr(S_UPDATE_INSTALL), otaNewVersion());
            outlinedButton(24, 490, 552, 82, iconDownload, label, T_UPDATE_INSTALL);
        }
        else
            outlinedButton(24, 490, 552, 82, iconDownload, tr(S_UPDATE_CHECK), T_UPDATE_CHECK);
    }
    show(full);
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
        goTo(SCR_WIFI_OFF);
}

static void openSetup()
{
    wifiStartSetup(); // scans for networks first (a few seconds)
    goTo(SCR_WIFI_SETUP);
}

void openWifiSetupFromSetup()
{
    fromSetup = true;
    wifiAskCity(true); // the phone page asks for the city too
    openSetup();
}

// The simulator has no wifi.cpp; without its own, the phone page just doesn't ask.
__attribute__((weak)) void wifiAskCity(bool) {}

// Leaving the phone setup (T5): back to where it was opened from.
static void leaveWifiSetup(bool connected)
{
    wifiAskCity(false);
    if (fromSetup)
    {
        fromSetup = false;
        // Connected: the city came from the phone and the time comes over Wi-Fi,
        // so O3 and O4 are skipped. Not connected: back to the Wi-Fi question.
        if (connected)
            setupCityFromPhone();
        goTo(connected ? SCR_SETUP_ALARM : SCR_SETUP_WIFI);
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
    if (screen == SCR_CLOCK_SET && clockIsAuto() && nowMinuteOfDay() != shownClockMinute)
        drawScreen(false); // T9a shows the running time
    if (!wifiTakeChange() || !(isTechScreen(screen) || screen == SCR_SETUP_WIFI))
        return;
    WifiState st = wifiState();
    if (screen == SCR_WIFI_SETUP)
    {
        if (st == WIFI_CONNECTED)
            leaveWifiSetup(true);
        else if (st == WIFI_IDLE)
        {
            if (fromSetup)
                leaveWifiSetup(wifiHasCredentials() && !wifiLastAttemptFailed());
            else
                goTo(wifiHasCredentials() && !wifiLastAttemptFailed() ? SCR_WIFI_ON : SCR_WIFI_OFF);
        }
        else
            drawScreen(false);
    }
    else if (screen == SCR_WIFI_OFF && st == WIFI_CONNECTED)
        goTo(SCR_WIFI_ON);
    else
        drawScreen(false);
}

void techTarget(uint8_t id)
{
    if (id == T_BACK)
    {
        if (screen == SCR_TECH)
            goTo(SCR_SETTINGS);
        else if (screen == SCR_WIFI_SETUP)
        {
            wifiStopSetup();
            leaveWifiSetup(false);
        }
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
        else if (id == T_TECH_RESET)
            goTo(SCR_RESET);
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

    case SCR_NIGHT_MODE:
        if (id == T_NIGHT_SUN || id == T_NIGHT_CUSTOM)
        {
            nightMode = id == T_NIGHT_SUN ? NIGHT_SUN : NIGHT_CUSTOM;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_HOUR_UP || id == T_HOUR_DOWN)
        {
            nightStartMinute = (nightStartMinute + (id == T_HOUR_UP ? 60 : 1380)) % 1440;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_MIN_UP || id == T_MIN_DOWN)
        {
            int h = nightStartMinute / 60, m = nightStartMinute % 60 / 5 * 5;
            m = (m + (id == T_MIN_UP ? 5 : 55)) % 60;
            nightStartMinute = h * 60 + m;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_ALARM_DONE)
            goTo(SCR_TECH);
        break;

    case SCR_WIFI_OFF:
        if (id == T_WIFI_CONNECT)
            openSetup();
        break;

    case SCR_WIFI_SETUP:
        if (id == T_WIFI_CANCEL)
        {
            wifiStopSetup();
            leaveWifiSetup(false);
        }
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
            if (!clockIsAuto())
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
            goTo(SCR_TECH);
        break;

    case SCR_WIFI_ON:
        if (id == T_WIFI_CHANGE)
            openSetup();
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
            otaOnProgress = updateProgress;
            otaInstall(); // blocks while downloading; the bar redraws as it goes
            drawScreen(false);
        }
        break;

    default:
        break;
    }
}
