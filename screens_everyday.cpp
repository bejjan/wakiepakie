// Everyday screens: clock (E1 digital, E1b analog), set alarm (E2, E2c),
// night (E3) and "too early" (E4). Also the screen dispatcher and the
// time-based behaviour every screen shares.

#include "screens.h"

ScreenId screen = SCR_CLOCK;
unsigned long lastInteraction = 0;

static unsigned long enteredAt = 0; // millis() when the current screen was entered
static unsigned long nightOverrideUntil = 0;
static int lastMinute = -1;
static int lastFiredMinute = -1;

// ---- Time --------------------------------------------------------------------

int nowMinuteOfDay()
{
    display.rtc.getRtcData();
    return display.rtc.getHour() * 60 + display.rtc.getMinute();
}

int wakeMinuteOfDay()
{
    return alarmEnabled ? alarmHour * 60 + alarmMinute : DEFAULT_WAKE_MINUTE;
}

bool isNight(int m)
{
    int start = nightStartMinute, wake = wakeMinuteOfDay();
    if (start == wake)
        return false;
    return start > wake ? (m >= start || m < wake) : (m >= start && m < wake);
}

ScreenId homeScreen()
{
    if (nightOverrideUntil && (long)(millis() - nightOverrideUntil) < 0)
        return SCR_CLOCK;
    nightOverrideUntil = 0;
    return isNight(nowMinuteOfDay()) ? SCR_NIGHT : SCR_CLOCK;
}

void everydayLongPress()
{
    if (screen != SCR_NIGHT && screen != SCR_TOO_EARLY)
        return;
    nightOverrideUntil = millis() + 180000;
    goTo(SCR_CLOCK);
}

// ---- Dispatcher --------------------------------------------------------------

void drawScreen(bool full)
{
    clearTargets();
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(BLACK);
    switch (screen)
    {
    case SCR_CLOCK: drawClock(full); break;
    case SCR_SET_ALARM: drawSetAlarm(full); break;
    case SCR_ALARM_CONFIRM: drawAlarmConfirm(full); break;
    case SCR_NIGHT: drawNight(full); break;
    case SCR_TOO_EARLY: drawTooEarly(full); break;
    case SCR_SETTINGS: drawSettingsMenu(full); break;
    case SCR_VOLUME: drawVolumePage(full); break;
    case SCR_TUNE: drawTunePage(full); break;
    case SCR_WILD: drawWildPage(full); break;
    case SCR_CLOCK_STYLE: drawClockStylePage(full); break;
    case SCR_GATE: drawGate(full); break;
    case SCR_TECH: drawTechMenu(full); break;
    case SCR_LANGUAGE: drawLanguagePage(full); break;
    case SCR_NIGHT_MODE: drawNightModePage(full); break;
    case SCR_WIFI_OFF: drawWifiOffPage(full); break;
    case SCR_WIFI_SETUP: drawWifiSetupPage(full); break;
    case SCR_WIFI_ON: drawWifiOnPage(full); break;
    case SCR_UPDATE: drawUpdatePage(full); break;
    case SCR_TESTS: drawTests(full); break;
    case SCR_SHOW: drawShow(full); break;
    }
}

void goTo(ScreenId s, bool full)
{
    // Leaving the dark screens: the frontlight was only for them.
    if ((screen == SCR_TOO_EARLY || screen == SCR_NIGHT) && s != SCR_TOO_EARLY && s != SCR_NIGHT)
        display.frontlight.setState(false);
    // Leaving the Wi-Fi pages: stop the setup portal, and let the radio go off again.
    if (screen == SCR_WIFI_SETUP && s != SCR_WIFI_SETUP && s != SCR_WIFI_ON && wifiState() == WIFI_SETUP)
        wifiStopSetup();
    bool wifiPage = s == SCR_WIFI_ON || s == SCR_WIFI_SETUP || s == SCR_UPDATE;
    if ((screen == SCR_WIFI_ON || screen == SCR_UPDATE) && !wifiPage)
        wifiRelease();
    // Night is drawn white on black: switching to or from it gets a full refresh.
    bool dark = s == SCR_NIGHT || s == SCR_TOO_EARLY;
    bool wasDark = screen == SCR_NIGHT || screen == SCR_TOO_EARLY;
    screen = s;
    enteredAt = lastInteraction = millis(); // a new screen restarts the idle timer
    drawScreen(full || dark != wasDark);
}

void onTarget(uint8_t id)
{
    if (screen == SCR_SHOW)
        showTarget(id);
    else if (isTechScreen(screen))
        techTarget(id);
    else if (screen <= SCR_TOO_EARLY)
        everydayTarget(id);
    else
        settingsTarget(id);
}

void screensTick()
{
    if (showActive())
    {
        showTick();
        return;
    }
    techTick();

    static unsigned long lastPoll = 0;
    if (millis() - lastPoll < 500)
        return;
    lastPoll = millis();

    int m = nowMinuteOfDay();

    // The alarm.
    if (alarmEnabled && m == alarmHour * 60 + alarmMinute && lastFiredMinute != m)
    {
        lastFiredMinute = m;
        showStart();
        return;
    }

    unsigned long inScreen = millis() - enteredAt;
    if (screen == SCR_ALARM_CONFIRM && inScreen > 2500)
        goTo(homeScreen());
    else if (screen == SCR_TOO_EARLY && inScreen > 10000)
        goTo(SCR_NIGHT);
    else if (screen != SCR_CLOCK && screen != SCR_NIGHT && screen != SCR_TOO_EARLY && screen != SCR_WIFI_SETUP &&
             millis() - lastInteraction > 120000)
        goTo(homeScreen()); // two idle minutes on any other screen: back home

    if (m != lastMinute)
    {
        if (m == 3 * 60)
            wifiConnect(false); // the daily clock sync, at 03:00
        bool newHour = lastMinute >= 0 && m / 60 != lastMinute / 60;
        lastMinute = m;
        if (screen == SCR_CLOCK || screen == SCR_NIGHT)
        {
            ScreenId home = homeScreen();
            if (home != screen)
                goTo(home, true);
            else
                drawScreen(screen == SCR_NIGHT && newHour); // hourly clean-up at night: the flash is dark anyway
        }
    }
}

// ---- Shared pieces -----------------------------------------------------------

static void formatTime(char *buf, size_t size, int h, int m)
{
    snprintf(buf, size, "%02d:%02d", h, m);
}

static void drawDate(int16_t x, int16_t baseline, uint16_t color)
{
    char buf[40];
    snprintf(buf, sizeof(buf), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
             monthShortName(display.rtc.getMonth()));
    capitalizeFirst(buf);
    display.setFont(&FreeSans18pt8b);
    display.setTextColor(color);
    printLeft(buf, x, baseline);
    display.setTextColor(BLACK);
}

static void drawGearButton()
{
    display.fillRoundRect(496, 20, 84, 84, 16, BLACK);
    display.fillRoundRect(500, 24, 76, 76, 13, WHITE);
    iconGear(538, 62, 46, BLACK);
    addTarget(T_GEAR, 496, 20, 84, 84);
}

static void drawAlarmCard(int16_t y, int16_t h)
{
    display.fillRoundRect(24, y, 552, h, 18, BLACK);
    display.fillRoundRect(28, y + 4, 544, h - 8, 15, WHITE);
    iconBell(78, y + h / 2, 38, BLACK);
    char t[8], label[40];
    formatTime(t, sizeof(t), alarmHour, alarmMinute);
    snprintf(label, sizeof(label), tr(S_CLOCK_ALARM_BUTTON), t);
    display.setFont(&FreeSans18pt8b);
    printLeft(label, 114, y + h / 2 + 12);
    drawPill(466, y + (h - 66) / 2, 94, 66, tr(alarmEnabled ? S_COMMON_ON : S_COMMON_OFF), alarmEnabled);
    addTarget(T_ALARM_CARD, 24, y, 552, h);
}

void drawDial(int16_t cx, int16_t cy, int16_t r, int hour, int minute, bool numbers, int sunHour)
{
    float k = r / 170.0f;
    for (int i = 0; i < max(2, (int)(4 * k)); i++)
        display.drawCircle(cx, cy, r - i, BLACK);
    for (int i = 0; i < 60; i++)
    {
        bool hourTick = i % 5 == 0;
        if (!numbers && !hourTick)
            continue;
        float a = (i * 6 - 90) * DEG_TO_RAD;
        float r0 = r - (hourTick ? 18 : 10) * k, r1 = r - 5 * k;
        fillThickLine(cx + r0 * cosf(a), cy + r0 * sinf(a), cx + r1 * cosf(a), cy + r1 * sinf(a),
                      (hourTick ? 5 : 2) * max(k, 0.6f), BLACK);
    }
    if (numbers)
    {
        display.setFont(&FreeSans18pt8b);
        for (int n = 1; n <= 12; n++)
        {
            float a = (n * 30 - 90) * DEG_TO_RAD;
            float x = cx + 118 * k * cosf(a), y = cy + 118 * k * sinf(a);
            if (n == sunHour)
                iconSun(x, y, 46, BLACK);
            else
            {
                char num[3];
                snprintf(num, sizeof(num), "%d", n);
                printCentered(num, x, y + 12);
            }
        }
    }
    float ha = ((hour % 12 + minute / 60.0f) * 30 - 90) * DEG_TO_RAD, ma = (minute * 6 - 90) * DEG_TO_RAD;
    fillThickLine(cx - 14 * k * cosf(ha), cy - 14 * k * sinf(ha), cx + 90 * k * cosf(ha), cy + 90 * k * sinf(ha),
                  13 * k, BLACK);
    fillThickLine(cx - 18 * k * cosf(ma), cy - 18 * k * sinf(ma), cx + 138 * k * cosf(ma), cy + 138 * k * sinf(ma),
                  7 * k, BLACK);
    display.fillCircle(cx, cy, 10 * k, BLACK);
    display.fillCircle(cx, cy, 3 * k, WHITE);
}

// ---- E1 / E1b: clock -----------------------------------------------------------

void drawClock(bool full)
{
    display.rtc.getRtcData();
    int h = display.rtc.getHour(), m = display.rtc.getMinute();
    drawDate(28, 72, BLACK);
    drawGearButton();

    if (clockStyle == CLOCK_ANALOG)
    {
        int sun = alarmEnabled ? (alarmHour % 12 == 0 ? 12 : alarmHour % 12) : 0;
        drawDial(300, 290, 170, h, m, true, sun);
        drawAlarmCard(480, 96);
    }
    else
    {
        char t[8];
        formatTime(t, sizeof(t), h, m);
        display.setFont(&FreeSansBold24pt8b);
        display.setTextSize(4);
        printCentered(t, 300, 262);
        display.setTextSize(1);

        // The sleeping head and what it says.
        drawArt(ART_HEAD_ASLEEP_160, 24, 296, BLACK);
        drawSpeechBox(192, 328, 384, 98, 4, 180, 446);
        char bubble[48];
        int now = h * 60 + m, wake = wakeMinuteOfDay();
        if (!alarmEnabled)
            snprintf(bubble, sizeof(bubble), "%s", tr(S_ALARM_OFF_HINT));
        else if (now >= wake && now < 10 * 60)
            snprintf(bubble, sizeof(bubble), "%s", tr(S_CLOCK_BUBBLE_BREAKFAST));
        else
            snprintf(bubble, sizeof(bubble), tr(S_CLOCK_BUBBLE), alarmHour);
        // One line if it fits, else wrapped onto two at the last space that fits.
        display.setFont(&FreeSans18pt8b);
        if (textWidth(bubble) <= 350)
            printLeft(bubble, 214, 388);
        else
        {
            char first[48];
            int cut = -1, sentenceCut = -1;
            for (int i = 0; bubble[i]; i++)
                if (bubble[i] == ' ')
                {
                    snprintf(first, sizeof(first), "%.*s", i, bubble);
                    if (textWidth(first) <= 350)
                    {
                        cut = i;
                        if (i > 0 && (bubble[i - 1] == '.' || bubble[i - 1] == '!'))
                            sentenceCut = i; // prefer breaking after a sentence
                    }
                }
            if (sentenceCut >= 0)
                cut = sentenceCut;
            char second[48];
            if (cut < 0)
                cut = strlen(bubble);
            snprintf(first, sizeof(first), "%.*s", cut, bubble);
            snprintf(second, sizeof(second), "%s", bubble[cut] ? bubble + cut + 1 : "");
            fitText(second, second, sizeof(second), 350);
            printLeft(first, 214, 370);
            printLeft(second, 214, 406);
        }

        drawAlarmCard(470, 106);
    }
    show(full);
}

// ---- E2: set alarm -------------------------------------------------------------

void drawNumberCard(int16_t x, int value)
{
    const int16_t y = 152, w = 236, h = 290;
    drawPanel(x, y, w, h);
    display.fillRoundRect(x + 18, y + 18, w - 36, 58, 12, BLACK);
    iconChevron(x + w / 2, y + 47, 50, true, WHITE);
    display.fillRoundRect(x + 18, y + h - 76, w - 36, 58, 12, BLACK);
    iconChevron(x + w / 2, y + h - 47, 50, false, WHITE);
    char v[4];
    snprintf(v, sizeof(v), "%02d", value);
    display.setFont(&FreeSansBold24pt8b);
    display.setTextSize(3);
    printCentered(v, x + w / 2, y + h / 2 + 52);
    display.setTextSize(1);
}

void drawSetAlarm(bool full)
{
    drawStripes(0, 0, 600, 600, 26, 2, BLACK);
    titleBar(tr(S_ALARM_TITLE));

    const char *question = tr(alarmEnabled ? S_ALARM_QUESTION : S_ALARM_OFF_HINT);
    display.setFont(&FreeSans12pt8b);
    int16_t qw = textWidth(question) + 26;
    drawSpeechBox(24, 104, qw, 38, 2);
    printLeft(question, 37, 131);

    drawNumberCard(24, alarmHour);
    drawNumberCard(340, alarmMinute);
    display.fillRoundRect(288, 262, 26, 26, 7, BLACK);
    display.fillRoundRect(288, 322, 26, 26, 7, BLACK);
    addTarget(T_HOUR_UP, 24, 152, 236, 120, true);
    addTarget(T_HOUR_DOWN, 24, 322, 236, 120, true);
    addTarget(T_MIN_UP, 340, 152, 236, 120, true);
    addTarget(T_MIN_DOWN, 340, 322, 236, 120, true);

    // PÅ / AV switch; the knob is the parent's face, awake or asleep.
    display.fillRoundRect(32, 478, 270, 100, 50, BLACK); // shadow
    display.fillRoundRect(24, 470, 270, 100, 50, BLACK);
    display.setFont(&FreeSansBold24pt8b);
    if (alarmEnabled)
    {
        display.setTextColor(WHITE);
        printLeft(tr(S_COMMON_ON), 54, 537);
        display.setTextColor(BLACK);
        display.fillCircle(244, 520, 43, WHITE);
        drawArt(ART_KNOB_ON, 200, 476, BLACK);
    }
    else
    {
        display.fillRoundRect(29, 475, 260, 90, 45, WHITE);
        printLeft(tr(S_COMMON_OFF), 190, 537);
        display.fillCircle(74, 520, 46, BLACK);
        display.fillCircle(74, 520, 43, WHITE);
        drawArt(ART_KNOB_OFF, 30, 476, BLACK);
    }
    addTarget(T_ALARM_SWITCH, 24, 470, 270, 100);

    drawDoneButton(T_ALARM_DONE);
    show(full);
}

void drawDoneButton(uint8_t id)
{
    display.fillRoundRect(324, 478, 260, 100, 18, BLACK); // shadow
    display.fillRoundRect(316, 470, 260, 100, 18, BLACK);
    display.drawRoundRect(318, 472, 256, 96, 16, WHITE);
    iconCheck(370, 520, 44, WHITE);
    display.setFont(&FreeSansBold24pt8b);
    display.setTextColor(WHITE);
    printLeft(tr(S_ALARM_DONE_BUTTON), 402, 537);
    display.setTextColor(BLACK);
    addTarget(id, 316, 470, 260, 100);
}

static ScreenId alarmReturn = SCR_CLOCK;

void openSetAlarm(ScreenId returnTo)
{
    alarmReturn = returnTo;
    goTo(SCR_SET_ALARM);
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
    drawArt2x(ART_FACE_THUMBSUP, 0, 0, BLACK);
    char t[8], line[48];
    formatTime(t, sizeof(t), alarmHour, alarmMinute);
    snprintf(line, sizeof(line), tr(S_ALARM_CONFIRM_SHOUT), t);
    burstText(line, 300, 548, 280, 44, WHITE, BLACK);
    addTarget(T_ANYWHERE, 0, 0, 600, 600);
    show(full);
}

// ---- E3: night -----------------------------------------------------------------

void drawNight(bool full)
{
    display.fillScreen(BLACK);
    display.rtc.getRtcData();
    char t[8];
    formatTime(t, sizeof(t), display.rtc.getHour(), display.rtc.getMinute());
    display.setTextColor(WHITE);
    display.setFont(&FreeSansBold24pt8b);
    display.setTextSize(2);
    printCentered(t, 300, 88);
    display.setTextSize(1);

    iconMoon(500, 78, 60, WHITE, BLACK);
    iconSparkle(80, 150, 30, WHITE);
    iconSparkle(524, 205, 20, WHITE);
    iconSparkle(94, 394, 18, WHITE);
    iconSparkle(541, 432, 30, WHITE);
    drawArt(ART_HEAD_ASLEEP_300, 150, 130, WHITE);

    iconBell(230, 553, 36, WHITE);
    if (alarmEnabled)
        formatTime(t, sizeof(t), alarmHour, alarmMinute);
    else
        snprintf(t, sizeof(t), "%s", tr(S_COMMON_OFF));
    display.setFont(&FreeSansBold24pt8b);
    printLeft(t, 262, 569);
    display.setTextColor(BLACK);

    addTarget(T_ANYWHERE, 0, 0, 600, 600);
    show(full);
}

// ---- E4: too early -----------------------------------------------------------------

void drawTooEarly(bool full)
{
    display.fillScreen(BLACK);
    drawArt(ART_HEAD_SCRUNCH_300, 0, 120, WHITE);

    // Speech bubble on the right, pointing at the head.
    display.fillRoundRect(305, 105, 280, 185, 70, WHITE);
    display.fillTriangle(340, 270, 395, 282, 322, 305, WHITE);
    display.setFont(&FreeSans18pt8b);
    textLines(tr(S_NIGHT_TOO_EARLY), 445, 188, 40, true);

    // Moon, 8 dots, sun: the dots fill as the night passes.
    int start = nightStartMinute, wake = wakeMinuteOfDay(), now = nowMinuteOfDay();
    int length = (wake - start + 1440) % 1440, passed = (now - start + 1440) % 1440;
    int filled = length ? constrain(passed * 8 / length, 0, 8) : 8;
    iconMoon(48, 512, 50, WHITE, BLACK);
    for (int i = 0; i < 8; i++)
    {
        int16_t x = 122 + i * 52;
        if (i < filled)
            display.fillCircle(x, 512, 19, WHITE);
        else
            for (int k = 0; k < 3; k++)
                display.drawCircle(x, 512, 19 - k, WHITE);
    }
    iconSun(548, 512, 52, WHITE);

    int left = 8 - filled;
    char line[48];
    if (left == 1)
        snprintf(line, sizeof(line), "%s", tr(S_NIGHT_DOTS_LEFT_ONE));
    else
        snprintf(line, sizeof(line), tr(S_NIGHT_DOTS_LEFT), left);
    display.setTextColor(WHITE);
    display.setFont(&FreeSans18pt8b);
    printCentered(line, 300, 575);
    display.setTextColor(BLACK);

    addTarget(T_ANYWHERE, 0, 0, 600, 600);
    show(full);
}

// ---- Taps --------------------------------------------------------------------------

void everydayTarget(uint8_t id)
{
    switch (screen)
    {
    case SCR_CLOCK:
        if (id == T_GEAR)
            goTo(SCR_SETTINGS);
        else if (id == T_ALARM_CARD)
            openSetAlarm(SCR_CLOCK);
        break;

    case SCR_SET_ALARM:
        if (id == T_BACK)
            goTo(alarmReturn == SCR_CLOCK ? homeScreen() : alarmReturn);
        else if (id == T_HOUR_UP || id == T_HOUR_DOWN)
        {
            alarmHour = (alarmHour + (id == T_HOUR_UP ? 1 : 23)) % 24;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_MIN_UP || id == T_MIN_DOWN)
        {
            alarmMinute = (alarmMinute / 5 * 5 + (id == T_MIN_UP ? 5 : 55)) % 60;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_ALARM_SWITCH)
        {
            alarmEnabled = !alarmEnabled;
            saveSettings();
            drawScreen(false);
        }
        else if (id == T_ALARM_DONE)
            goTo(alarmEnabled ? SCR_ALARM_CONFIRM : homeScreen());
        break;

    case SCR_ALARM_CONFIRM:
        goTo(homeScreen());
        break;

    case SCR_NIGHT:
        // A tap at night: light up for 10 s and say it's too early.
        display.frontlight.setState(true);
        display.frontlight.setBrightness(20);
        goTo(SCR_TOO_EARLY);
        break;

    case SCR_TOO_EARLY:
        goTo(SCR_NIGHT);
        break;

    default:
        break;
    }
}
