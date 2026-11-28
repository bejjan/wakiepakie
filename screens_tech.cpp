// TEKNIK, the technical settings behind the black tile in her menu: the
// menu (T1), night mode (T3), Wi-Fi (T4-T6) and updates (T7). The language page (T2) and the tests live in
// screens_settings.cpp.

#include "screens.h"
#include "qr_wifi_setup.h"

#include <time.h>

static OtaState shownOta = OTA_IDLE; // the update state the page last showed
static int shownProgress = -1;

bool isTechScreen(ScreenId s)
{
    return s == SCR_TECH || s == SCR_NIGHT_MODE || s == SCR_WIFI_OFF || s == SCR_WIFI_SETUP || s == SCR_WIFI_ON ||
           s == SCR_UPDATE;
}

// ---- T1: the TEKNIK menu ------------------------------------------------------------

static void iconWifiRow(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconWifi(cx, cy, s, c); }
static void iconMoonRow(int16_t cx, int16_t cy, int16_t s, uint16_t c) { iconMoon(cx, cy, s, c, WHITE); }

static void techRow(int k, void (*icon)(int16_t, int16_t, int16_t, uint16_t), Str label, const char *value, uint8_t id)
{
    int16_t y = 108 + 80 * k;
    drawPanel(24, y, 544, 66, false, 6);
    icon(60, y + 33, 32, BLACK);
    display.setFont(&FreeSans18pt8b);
    printLeft(tr(label), 96, y + 44);
    display.setFont(&FreeSans12pt8b);
    char v[40];
    fitText(value, v, sizeof(v), 190);
    int16_t pw = textWidth(v) + 28;
    drawPill(520 - pw, y + 16, pw, 34, v);
    display.setFont(&FreeSans18pt8b);
    printLeft(">", 534, y + 44);
    addTarget(id, 24, y, 544, 66);
}

void drawTechMenu(bool full)
{
    titleBar(tr(S_TECH_TITLE));

    char wifi[40], night[24], night2[32], version[16];
    if (wifiHasCredentials())
        wifiSsid(wifi, sizeof(wifi));
    else
        snprintf(wifi, sizeof(wifi), "%s", tr(S_WIFI_NOT_CONNECTED));
    snprintf(night, sizeof(night), "%02d:%02d", nightStartMinute / 60, nightStartMinute % 60);
    snprintf(night2, sizeof(night2), tr(S_TECH_NIGHT_VALUE), night);
    snprintf(version, sizeof(version), "v%s", FW_VERSION);

    techRow(0, iconWifiRow, S_TECH_WIFI, wifi, T_TECH_WIFI);
    techRow(1, iconGlobe, S_SETTINGS_LANGUAGE, languageName(language), T_TECH_LANGUAGE);
    techRow(2, iconMoonRow, S_TECH_NIGHT, night2, T_TECH_NIGHT);
    techRow(3, iconClock, S_TECH_CLOCK, tr(wifiHasCredentials() ? S_TECH_CLOCK_VALUE : S_TECH_CLOCK_MANUAL),
            T_TECH_CLOCK);
    techRow(4, iconDownload, S_TECH_UPDATE, version, T_TECH_UPDATE);
    techRow(5, iconSpeaker, S_TECH_TEST, tr(S_TECH_TEST_VALUE), T_TECH_TEST);
    show(full);
}

// ---- T3: night mode -------------------------------------------------------------------

void drawNightModePage(bool full)
{
    drawStripes(0, 0, 600, 600, 26, 2, BLACK);
    titleBar(tr(S_NIGHT_TITLE));
    display.setFont(&FreeSans12pt8b);
    const char *q = tr(S_NIGHT_QUESTION);
    drawSpeechBox(24, 104, textWidth(q) + 26, 38, 2);
    printLeft(q, 37, 131);

    drawNumberCard(24, 152, 290, nightStartMinute / 60);
    drawNumberCard(340, 152, 290, nightStartMinute % 60);
    display.fillRoundRect(288, 262, 26, 26, 7, BLACK);
    display.fillRoundRect(288, 322, 26, 26, 7, BLACK);
    addTarget(T_HOUR_UP, 24, 152, 236, 120, true);
    addTarget(T_HOUR_DOWN, 24, 322, 236, 120, true);
    addTarget(T_MIN_UP, 340, 152, 236, 120, true);
    addTarget(T_MIN_DOWN, 340, 322, 236, 120, true);

    // "Morgon = när väckningen ringer"
    drawPanel(24, 470, 270, 100, false, 6);
    iconMoon(58, 512, 30, BLACK, WHITE);
    display.setFont(&FreeSans12pt8b);
    textLines(tr(S_NIGHT_MORNING_HINT), 86, 510, 26, false);

    drawDoneButton(T_ALARM_DONE);
    show(full);
}

// ---- T4: Wi-Fi, not connected ------------------------------------------------------------

static void statusPanel(bool crossed, const char *title)
{
    drawPanel(24, 118, 544, 222);
    iconWifi(95, 184, 80, BLACK, crossed);
    display.setFont(&FreeSansBold24pt8b);
    printLeft(title, 164, 190);
}

void drawWifiOffPage(bool full)
{
    titleBar(tr(S_WIFI_TITLE));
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

    display.setFont(&FreeSans12pt8b);
    printCentered(tr(S_WIFI_OFFLINE_OK), 300, 540);
    show(full);
}

// ---- T5: setup with the phone --------------------------------------------------------------

static void outlinedButton(int16_t x, int16_t y, int16_t w, int16_t h, void (*icon)(int16_t, int16_t, int16_t, uint16_t),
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

static void formatLastSync(char *out, size_t size)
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

void techTick()
{
    if (screen == SCR_UPDATE && otaState() != shownOta)
        drawScreen(false); // the update moved on: checking, found, failed...
    if (!wifiTakeChange() || !isTechScreen(screen))
        return;
    WifiState st = wifiState();
    if (screen == SCR_WIFI_SETUP)
    {
        if (st == WIFI_CONNECTED)
            goTo(SCR_WIFI_ON);
        else if (st == WIFI_IDLE)
            goTo(wifiHasCredentials() && !wifiLastAttemptFailed() ? SCR_WIFI_ON : SCR_WIFI_OFF);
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
            openWifi();
        }
        else
            goTo(SCR_TECH);
        return;
    }
    switch (screen)
    {
    case SCR_TECH:
        if (id == T_TECH_WIFI || id == T_TECH_CLOCK)
            openWifi();
        else if (id == T_TECH_LANGUAGE)
            goTo(SCR_LANGUAGE);
        else if (id == T_TECH_NIGHT)
            goTo(SCR_NIGHT_MODE);
        else if (id == T_TECH_UPDATE)
        {
            goTo(SCR_UPDATE);
            wifiConnect(true);
        }
        else if (id == T_TECH_TEST)
            goTo(SCR_TESTS);
        break;

    case SCR_NIGHT_MODE:
        if (id == T_HOUR_UP || id == T_HOUR_DOWN)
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
            openWifi();
        }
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
