// wakiepakie — alarm clock proof of concept for the Inkplate 4TEMPERA.
//
// Clock screen (600x600): big clock, date, alarm time with touch buttons to
// change it and switch it on/off, and a menu button (top right) for Settings.
// Settings: volume, screen demo, sound demo.
// When the alarm goes off, the frontlight fades up, a tune plays, and tapping
// anywhere on the screen stops it.
//
// Serial commands (115200 baud, one per line):
//   T HH:MM[:SS]   set the clock
//   A HH:MM        set the alarm (and switch it on)
//   V n            set the volume (1-5)
//   R              ring now (for testing)
//   X              stop ringing / stop a demo
//   D              screen demo
//   M              sound (music) demo
//   S              print status

#ifndef ARDUINO_INKPLATE4TEMPERA
#error "Select the Soldered Inkplate 4 TEMPERA board."
#endif

#include "app.h"
#include <Preferences.h>

Inkplate display(INKPLATE_1BIT);
Preferences prefs;

// ---- State -----------------------------------------------------------------

enum Screen
{
    SCREEN_CLOCK,
    SCREEN_SETTINGS,
};
Screen screen = SCREEN_CLOCK;

uint8_t alarmHour = 7;
uint8_t alarmMinute = 0;
bool alarmEnabled = true;

bool ringing = false;
unsigned long ringStartedAt = 0;
const unsigned long RING_TIMEOUT_MS = 2UL * 60UL * 1000UL; // give up after 2 min

int lastShownMinute = -1;
int lastFiredMinuteOfDay = -1; // so the alarm fires once per matching minute

Step alarmSteps[80];
int alarmStepCount = 0;
Step previewSteps[8];
int previewStepCount = 0;

// ---- Layout ----------------------------------------------------------------

struct Button
{
    int16_t x, y, w, h;
    const char *label;
};

// Clock screen
Button btnMenu = {515, 10, 75, 70, ""};
Button btnHourDown = {20, 500, 100, 80, "H-"};
Button btnHourUp = {130, 500, 100, 80, "H+"};
Button btnMinDown = {250, 500, 100, 80, "M-"};
Button btnMinUp = {360, 500, 100, 80, "M+"};
Button btnToggle = {470, 500, 110, 80, "ON"};

// Settings screen
Button btnBack = {20, 20, 130, 70, "Back"};
Button btnVolDown = {40, 190, 100, 90, "-"};
Button btnVolUp = {460, 190, 100, 90, "+"};
Button btnScreenDemo = {40, 370, 520, 90, "Screen demo"};
Button btnSoundDemo = {40, 480, 520, 90, "Sound demo"};

// ---- Helpers ---------------------------------------------------------------

void printCentered(const char *text, int16_t centerX, int16_t baselineY)
{
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(text, 0, baselineY, &x1, &y1, &w, &h);
    display.setCursor(centerX - (int16_t)w / 2 - x1, baselineY);
    display.print(text);
}

void drawButton(const Button &b, bool filled)
{
    if (filled)
        display.fillRoundRect(b.x, b.y, b.w, b.h, 12, BLACK);
    else
        display.drawRoundRect(b.x, b.y, b.w, b.h, 12, BLACK);
    display.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 11, BLACK);
    display.setFont(&FreeSans18pt7b);
    display.setTextSize(1);
    display.setTextColor(filled ? WHITE : BLACK);
    printCentered(b.label, b.x + b.w / 2, b.y + b.h / 2 + 12);
    display.setTextColor(BLACK);
}

void drawMenuButton(const Button &b)
{
    display.drawRoundRect(b.x, b.y, b.w, b.h, 12, BLACK);
    display.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 11, BLACK);
    for (int i = 0; i < 3; i++) // hamburger icon
        display.fillRoundRect(b.x + 17, b.y + 18 + i * 14, b.w - 34, 6, 3, BLACK);
}

bool hit(const Button &b, uint16_t x, uint16_t y, int16_t pad = 0)
{
    return x >= b.x - pad && x < b.x + b.w + pad && y >= b.y - pad && y < b.y + b.h + pad;
}

bool pollTap(uint16_t *x, uint16_t *y)
{
    static bool wasTouching = false;
    if (!display.touchscreen.available())
        return false;
    uint16_t xs[2], ys[2];
    uint8_t n = display.touchscreen.getData(xs, ys);
    bool touching = n > 0;
    bool pressed = touching && !wasTouching; // finger-down only
    wasTouching = touching;
    if (!pressed)
        return false;
    *x = xs[0];
    *y = ys[0];
    Serial.printf("Touch X=%d Y=%d\n", *x, *y);
    return true;
}

bool demoShouldStop()
{
    bool stop = false;
    while (Serial.available())
    {
        char c = Serial.read();
        if (c == 'x' || c == 'X')
            stop = true;
    }
    uint16_t x, y;
    return pollTap(&x, &y) || stop;
}

// Day of week, 0 = Sunday (Sakamoto's method).
uint8_t dayOfWeek(int y, int m, int d)
{
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3)
        y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

// Set the RTC from the time this sketch was compiled (only used when the RTC
// has never been set, so a reboot doesn't rewind the clock).
void setRtcFromBuildTime()
{
    const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";
    char mon[4] = {0};
    int day, year, hh, mm, ss;
    sscanf(__DATE__, "%3s %d %d", mon, &day, &year);
    sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss);
    int month = (strstr(months, mon) - months) / 3 + 1;
    display.rtc.setTime(hh, mm, ss);
    display.rtc.setDate(dayOfWeek(year, month, day), day, month, year);
    Serial.printf("RTC set from build time: %04d-%02d-%02d %02d:%02d:%02d\n", year, month, day, hh, mm, ss);
}

void saveSettings()
{
    prefs.putUChar("hour", alarmHour);
    prefs.putUChar("min", alarmMinute);
    prefs.putBool("on", alarmEnabled);
    prefs.putUChar("vol", audioGetVolume());
}

void printStatus()
{
    display.rtc.getRtcData();
    Serial.printf("Time %02d:%02d:%02d  Alarm %02d:%02d %s  Volume %d  %s\n", display.rtc.getHour(),
                  display.rtc.getMinute(), display.rtc.getSecond(), alarmHour, alarmMinute,
                  alarmEnabled ? "ON" : "OFF", audioGetVolume(), ringing ? "RINGING" : "");
}

// ---- Screens ---------------------------------------------------------------

void show(bool full)
{
    if (full)
        display.display();
    else
        display.partialUpdate(false, false);
}

void drawClockScreen(bool full)
{
    static const char *weekdays[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
    static const char *monthNames[] = {"January", "February", "March",     "April",   "May",      "June",
                                       "July",    "August",   "September", "October", "November", "December"};

    display.rtc.getRtcData();
    char buf[32];

    display.clearDisplay();
    display.setTextColor(BLACK);

    drawMenuButton(btnMenu);

    // Big clock
    display.setFont(&FreeSansBold24pt7b);
    display.setTextSize(4);
    snprintf(buf, sizeof(buf), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
    printCentered(buf, 300, 250);

    // Date
    display.setFont(&FreeSans18pt7b);
    display.setTextSize(1);
    uint8_t m = display.rtc.getMonth();
    snprintf(buf, sizeof(buf), "%s %d %s", weekdays[display.rtc.getWeekday() % 7], display.rtc.getDay(),
             (m >= 1 && m <= 12) ? monthNames[m - 1] : "");
    printCentered(buf, 300, 320);

    // Divider
    display.fillRect(40, 370, 520, 3, BLACK);

    // Alarm
    display.setFont(&FreeSans12pt7b);
    printCentered("ALARM", 300, 410);
    display.setFont(&FreeSansBold24pt7b);
    snprintf(buf, sizeof(buf), "%02d:%02d", alarmHour, alarmMinute);
    printCentered(buf, 300, 470);

    btnToggle.label = alarmEnabled ? "ON" : "OFF";
    drawButton(btnHourDown, false);
    drawButton(btnHourUp, false);
    drawButton(btnMinDown, false);
    drawButton(btnMinUp, false);
    drawButton(btnToggle, alarmEnabled);

    show(full);
}

void drawSettingsScreen(bool full)
{
    display.clearDisplay();
    display.setTextColor(BLACK);

    drawButton(btnBack, false);
    display.setFont(&FreeSansBold24pt7b);
    display.setTextSize(1);
    printCentered("Settings", 340, 70);

    // Volume
    display.setFont(&FreeSans18pt7b);
    printCentered("Volume", 300, 165);
    drawButton(btnVolDown, false);
    drawButton(btnVolUp, false);
    // Bars of increasing height between the - and + buttons.
    const int barW = 48, gap = 14, left = 160, bottom = 280;
    for (int i = 0; i < VOLUME_MAX; i++)
    {
        int h = 26 + i * 16;
        int x = left + i * (barW + gap);
        if (i < audioGetVolume())
            display.fillRoundRect(x, bottom - h, barW, h, 6, BLACK);
        else
            display.drawRoundRect(x, bottom - h, barW, h, 6, BLACK);
    }
    display.setFont(&FreeSans12pt7b);
    printCentered("Lower levels pulse the buzzer: buzzier sound", 300, 320);

    drawButton(btnScreenDemo, false);
    drawButton(btnSoundDemo, false);

    show(full);
}

void drawRingingScreen()
{
    display.clearDisplay();
    display.fillScreen(BLACK);
    display.setTextColor(WHITE);
    display.setFont(&FreeSansBold24pt7b);
    display.setTextSize(2);
    printCentered("Good", 300, 200);
    printCentered("morning!", 300, 300);
    display.setFont(&FreeSans18pt7b);
    display.setTextSize(1);
    printCentered("Tap anywhere to stop", 300, 450);
    display.setTextColor(BLACK);
    display.display();
}

void redraw(bool full)
{
    if (screen == SCREEN_CLOCK)
        drawClockScreen(full);
    else
        drawSettingsScreen(full);
}

// ---- Alarm -----------------------------------------------------------------

int frontlightLevel = 0;
unsigned long frontlightStepAt = 0;

void startRinging()
{
    Serial.println("Alarm: ringing");
    ringing = true;
    ringStartedAt = millis();
    frontlightLevel = 0;
    frontlightStepAt = 0;
    display.frontlight.setState(true);
    display.frontlight.setBrightness(0);
    drawRingingScreen();
    audioPlay(alarmSteps, alarmStepCount, true);
}

void stopRinging()
{
    Serial.println("Alarm: stopped");
    ringing = false;
    audioStop();
    display.frontlight.setBrightness(0);
    display.frontlight.setState(false);
    screen = SCREEN_CLOCK;
    drawClockScreen(true);
}

void serviceRinging()
{
    unsigned long now = millis();

    // Fade the frontlight up over ~30 seconds, like a sunrise.
    if (frontlightLevel < 63 && now - frontlightStepAt >= 500)
    {
        frontlightLevel++;
        display.frontlight.setBrightness(frontlightLevel);
        frontlightStepAt = now;
    }

    if (now - ringStartedAt >= RING_TIMEOUT_MS)
        stopRinging();
}

// ---- Demos -----------------------------------------------------------------

void runDemo(void (*demo)())
{
    audioStop();
    demo();
    audioStop();
    lastShownMinute = -1;
    redraw(true);
}

// ---- Input -----------------------------------------------------------------

void changeVolume(int delta)
{
    audioSetVolume(audioGetVolume() + delta);
    saveSettings();
    printStatus();
    drawSettingsScreen(false);
    audioPlay(previewSteps, previewStepCount, false);
}

void handleTouch()
{
    uint16_t x, y;
    if (!pollTap(&x, &y))
        return;

    if (ringing)
    {
        stopRinging();
        return;
    }

    if (screen == SCREEN_CLOCK)
    {
        bool changed = true;
        if (hit(btnMenu, x, y, 35)) // generous: it's small and in a corner
        {
            screen = SCREEN_SETTINGS;
            drawSettingsScreen(false);
            return;
        }
        else if (hit(btnHourDown, x, y))
            alarmHour = (alarmHour + 23) % 24;
        else if (hit(btnHourUp, x, y))
            alarmHour = (alarmHour + 1) % 24;
        else if (hit(btnMinDown, x, y))
            alarmMinute = (alarmMinute + 55) % 60; // 5-minute steps
        else if (hit(btnMinUp, x, y))
            alarmMinute = (alarmMinute + 5) % 60;
        else if (hit(btnToggle, x, y))
            alarmEnabled = !alarmEnabled;
        else
            changed = false;

        if (changed)
        {
            saveSettings();
            printStatus();
            drawClockScreen(false);
        }
    }
    else
    {
        if (hit(btnBack, x, y))
        {
            screen = SCREEN_CLOCK;
            drawClockScreen(false);
        }
        else if (hit(btnVolDown, x, y))
            changeVolume(-1);
        else if (hit(btnVolUp, x, y))
            changeVolume(+1);
        else if (hit(btnScreenDemo, x, y))
            runDemo(runScreenDemo);
        else if (hit(btnSoundDemo, x, y))
            runDemo(runSoundDemo);
    }
}

void handleSerial()
{
    static char line[32];
    static uint8_t len = 0;

    while (Serial.available())
    {
        char c = Serial.read();
        if (c != '\n' && c != '\r')
        {
            if (len < sizeof(line) - 1)
                line[len++] = c;
            continue;
        }
        if (len == 0)
            continue;
        line[len] = 0;
        len = 0;

        char cmd = toupper(line[0]);
        int h, m, s = 0;
        if (cmd == 'T' && sscanf(line + 1, "%d:%d:%d", &h, &m, &s) >= 2)
        {
            display.rtc.setTime(h, m, s);
            lastShownMinute = -1;
            lastFiredMinuteOfDay = -1;
        }
        else if (cmd == 'A' && sscanf(line + 1, "%d:%d", &h, &m) == 2)
        {
            alarmHour = h % 24;
            alarmMinute = m % 60;
            alarmEnabled = true;
            lastFiredMinuteOfDay = -1;
            saveSettings();
            if (!ringing && screen == SCREEN_CLOCK)
                drawClockScreen(false);
        }
        else if (cmd == 'V' && sscanf(line + 1, "%d", &h) == 1)
        {
            audioSetVolume(h);
            saveSettings();
            if (!ringing && screen == SCREEN_SETTINGS)
                drawSettingsScreen(false);
            audioPlay(previewSteps, previewStepCount, false);
        }
        else if (cmd == 'R')
            startRinging();
        else if (cmd == 'X')
        {
            if (ringing)
                stopRinging();
        }
        else if (cmd == 'D' && !ringing)
            runDemo(runScreenDemo);
        else if (cmd == 'M' && !ringing)
            runDemo(runSoundDemo);
        else if (cmd != 'S')
            Serial.println("Commands: T HH:MM[:SS] | A HH:MM | V 1-5 | R | X | D | M | S");
        printStatus();
    }
}

// ---- Main ------------------------------------------------------------------

void setup()
{
    Serial.begin(115200);
    display.begin();
    display.setFullUpdateThreshold(20); // full refresh every 20 partial updates to clear ghosting
    display.frontlight.setState(false);

    if (!display.touchscreen.init(true))
        Serial.println("Touchscreen init failed");

    prefs.begin("wakiepakie", false);
    alarmHour = prefs.getUChar("hour", 7);
    alarmMinute = prefs.getUChar("min", 0);
    alarmEnabled = prefs.getBool("on", true);

    audioBegin();
    audioSetVolume(prefs.getUChar("vol", VOLUME_MAX));

    alarmStepCount = buildMelody(alarmSteps, 78, WAKE_TUNE, WAKE_TUNE_LEN, 200, 25);
    alarmSteps[alarmStepCount++] = {0, 1500}; // pause before the tune repeats

    static const uint8_t preview[][2] = {{86, 1}, {90, 1}, {93, 2}};
    previewStepCount = buildMelody(previewSteps, 8, preview, 3, 110, 15);

    if (!display.rtc.isSet())
        setRtcFromBuildTime();

    Serial.println("wakiepakie PoC started");
    printStatus();

    static const Step hello[] = {{1319, 60}};
    audioPlay(hello, 1, false);

    drawClockScreen(true);
    display.rtc.getRtcData();
    lastShownMinute = display.rtc.getMinute();
}

void loop()
{
    handleSerial();
    handleTouch();

    if (ringing)
    {
        serviceRinging();
        return;
    }

    static unsigned long lastRtcPoll = 0;
    if (millis() - lastRtcPoll < 500)
        return;
    lastRtcPoll = millis();

    display.rtc.getRtcData();
    int minute = display.rtc.getMinute();
    int minuteOfDay = display.rtc.getHour() * 60 + minute;

    if (alarmEnabled && display.rtc.getHour() == alarmHour && minute == alarmMinute &&
        lastFiredMinuteOfDay != minuteOfDay)
    {
        lastFiredMinuteOfDay = minuteOfDay;
        startRinging();
        return;
    }

    if (minute != lastShownMinute)
    {
        lastShownMinute = minute;
        if (screen == SCREEN_CLOCK)
            drawClockScreen(false);
    }
}
