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
//   L              list the alarm tunes
//   N n            choose alarm tune n
//   P <rtttl>      play an RTTTL ringtone once (paste one in)
//   C <rtttl>      save an RTTTL ringtone as the "custom" tune and choose it
//   C              (no tune) delete the custom tune
//   I              chip, memory and storage info
//   E              switch language (Swedish / English)
//   G              go to the next screen (clock -> settings -> language)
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
    SCREEN_LANGUAGE,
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

const int TUNE_STEPS = 520;
Step alarmSteps[TUNE_STEPS];
int alarmStepCount = 0;
Step tuneSteps[TUNE_STEPS]; // tune previews and pasted tunes
Step previewSteps[8];       // volume preview
int previewStepCount = 0;

uint8_t tuneIndex = 0;
String customTune; // saved from serial with 'C'; empty if none

// ---- Layout ----------------------------------------------------------------

struct Button
{
    int16_t x, y, w, h;
    const char *label; // fixed label, used when str is -1
    int str;           // a translated label (Str), or -1
};

// Clock screen
Button btnLang = {10, 10, 90, 70, nullptr, S_LANGUAGE_BUTTON};
Button btnMenu = {515, 10, 75, 70, "", -1};
Button btnHourDown = {20, 500, 100, 80, nullptr, S_HOUR_DOWN};
Button btnHourUp = {130, 500, 100, 80, nullptr, S_HOUR_UP};
Button btnMinDown = {250, 500, 100, 80, nullptr, S_MIN_DOWN};
Button btnMinUp = {360, 500, 100, 80, nullptr, S_MIN_UP};
Button btnToggle = {470, 500, 110, 80, nullptr, S_COMMON_ON};

// Settings screen
Button btnBack = {20, 20, 150, 70, nullptr, S_BACK};
Button btnVolDown = {40, 155, 100, 80, "-", -1};
Button btnVolUp = {460, 155, 100, 80, "+", -1};
Button btnTunePrev = {40, 330, 90, 80, "<", -1};
Button btnTuneName = {140, 330, 320, 80, "", -1};
Button btnTuneNext = {470, 330, 90, 80, ">", -1};
Button btnScreenDemo = {40, 480, 250, 90, nullptr, S_SETTINGS_SCREEN_DEMO};
Button btnSoundDemo = {310, 480, 250, 90, nullptr, S_SETTINGS_SOUND_DEMO};

// Language screen. Language names are always shown in their own language.
Button btnLangSv = {100, 170, 400, 100, "Svenska", -1};
Button btnLangEn = {100, 300, 400, 100, "English", -1};
Button btnLangDone = {200, 470, 200, 90, nullptr, S_COMMON_DONE};

// ---- Helpers ---------------------------------------------------------------

void printCentered(const char *text, int16_t centerX, int16_t baselineY, int16_t maxWidth)
{
    char latin1[128];
    utf8ToLatin1(text, latin1, sizeof(latin1));
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(latin1, 0, baselineY, &x1, &y1, &w, &h);
    if ((int16_t)w > maxWidth)
        Serial.printf("WARN text too wide: \"%s\" is %d px, room for %d\n", text, w, maxWidth);
    display.setCursor(centerX - (int16_t)w / 2 - x1, baselineY);
    display.print(latin1);
}

uint16_t textWidth(const char *text)
{
    char latin1[128];
    utf8ToLatin1(text, latin1, sizeof(latin1));
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(latin1, 0, 0, &x1, &y1, &w, &h);
    return w;
}

void drawButton(const Button &b, bool filled)
{
    if (filled)
        display.fillRoundRect(b.x, b.y, b.w, b.h, 12, BLACK);
    else
        display.drawRoundRect(b.x, b.y, b.w, b.h, 12, BLACK);
    display.drawRoundRect(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 11, BLACK);
    display.setFont(&FreeSans18pt8b);
    display.setTextSize(1);
    display.setTextColor(filled ? WHITE : BLACK);
    const char *label = b.str >= 0 ? tr((Str)b.str) : b.label;
    printCentered(label, b.x + b.w / 2, b.y + b.h / 2 + 12, b.w - 12);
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

// ---- Tunes -----------------------------------------------------------------

int tuneCount()
{
    return BUILTIN_TUNE_COUNT + (customTune.length() ? 1 : 0);
}

const char *tuneText(int i)
{
    return i < BUILTIN_TUNE_COUNT ? BUILTIN_TUNES[i] : customTune.c_str();
}

// The part of an RTTTL string before the first ':'.
void tuneName(int i, char *out, size_t size)
{
    const char *t = tuneText(i);
    size_t n = 0;
    while (t[n] && t[n] != ':' && n < size - 1)
        n++;
    memcpy(out, t, n);
    out[n] = 0;
}

void buildAlarmSteps()
{
    int n = parseRtttl(tuneText(tuneIndex), alarmSteps, TUNE_STEPS - 1, nullptr);
    if (n <= 0)
        n = parseRtttl(BUILTIN_TUNES[0], alarmSteps, TUNE_STEPS - 1, nullptr);
    alarmSteps[n++] = {0, 1500}; // pause before the tune repeats
    alarmStepCount = n;
}

bool playTune(const char *text)
{
    audioStop();
    delay(10); // let the audio task let go of the buffer
    RtttlInfo info;
    int n = parseRtttl(text, tuneSteps, TUNE_STEPS, &info);
    if (n <= 0)
    {
        Serial.println("That isn't valid RTTTL (name:d=4,o=6,b=120:c,d,e,...)");
        return false;
    }
    Serial.printf("Playing \"%s\": %d notes, %.1f s, moved %+d octaves%s\n", info.name, info.notes,
                  info.totalMs / 1000.0f, info.octaveShift, info.fits ? "" : ", too wide: low notes capped");
    audioPlay(tuneSteps, n, false);
    return true;
}

void chooseTune(int i)
{
    int count = tuneCount();
    tuneIndex = ((i % count) + count) % count;
    prefs.putUChar("tune", tuneIndex);
    buildAlarmSteps();
}

void listTunes()
{
    char name[32];
    for (int i = 0; i < tuneCount(); i++)
    {
        tuneName(i, name, sizeof(name));
        Serial.printf("%c %d  %s%s\n", i == tuneIndex ? '*' : ' ', i, name, i >= BUILTIN_TUNE_COUNT ? " (custom)" : "");
    }
}

void printChipInfo()
{
    Serial.printf("Chip %s rev %d, %d cores at %lu MHz\n", ESP.getChipModel(), ESP.getChipRevision(),
                  ESP.getChipCores(), (unsigned long)ESP.getCpuFreqMHz());
    Serial.printf("Flash %lu KB; app %lu KB of %lu KB partition\n", (unsigned long)ESP.getFlashChipSize() / 1024,
                  (unsigned long)ESP.getSketchSize() / 1024,
                  (unsigned long)(ESP.getSketchSize() + ESP.getFreeSketchSpace()) / 1024);
    Serial.printf("Internal RAM heap %lu KB, free %lu KB (lowest %lu KB)\n", (unsigned long)ESP.getHeapSize() / 1024,
                  (unsigned long)ESP.getFreeHeap() / 1024, (unsigned long)ESP.getMinFreeHeap() / 1024);
    Serial.printf("PSRAM %lu KB, free %lu KB\n", (unsigned long)ESP.getPsramSize() / 1024,
                  (unsigned long)ESP.getFreePsram() / 1024);
}

void setLanguage(uint8_t lang)
{
    language = lang % LANG_COUNT;
    prefs.putUChar("lang", language);
    Serial.printf("Language: %s\n", languageName(language));
}

void toggleLanguage()
{
    setLanguage(language + 1);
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
    char name[32], date[40];
    tuneName(tuneIndex, name, sizeof(name));
    display.rtc.getRtcData();
    snprintf(date, sizeof(date), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
             monthName(display.rtc.getMonth()));
    capitalizeFirst(date);
    Serial.printf("%s %d  ", date, display.rtc.getYear());
    Serial.printf("Time %02d:%02d:%02d  Alarm %02d:%02d %s  Volume %d  Tune %s  %s  %s\n", display.rtc.getHour(),
                  display.rtc.getMinute(), display.rtc.getSecond(), alarmHour, alarmMinute,
                  alarmEnabled ? "ON" : "OFF", audioGetVolume(), name, languageName(language),
                  ringing ? "RINGING" : "");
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
    display.rtc.getRtcData();
    char buf[32];

    display.clearDisplay();
    display.setTextColor(BLACK);

    drawMenuButton(btnMenu);
    drawButton(btnLang, false);

    // Big clock
    display.setFont(&FreeSansBold24pt8b);
    display.setTextSize(4);
    snprintf(buf, sizeof(buf), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
    printCentered(buf, 300, 250);

    // Date
    display.setFont(&FreeSans18pt8b);
    display.setTextSize(1);
    uint8_t m = display.rtc.getMonth();
    snprintf(buf, sizeof(buf), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(), monthName(m));
    capitalizeFirst(buf);
    printCentered(buf, 300, 320);

    // Divider
    display.fillRect(40, 370, 520, 3, BLACK);

    // Alarm
    display.setFont(&FreeSans12pt8b);
    printCentered(tr(S_ALARM_TITLE), 300, 410);
    display.setFont(&FreeSansBold24pt8b);
    snprintf(buf, sizeof(buf), "%02d:%02d", alarmHour, alarmMinute);
    printCentered(buf, 300, 470);

    btnToggle.str = alarmEnabled ? S_COMMON_ON : S_COMMON_OFF;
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
    display.setFont(&FreeSansBold24pt8b);
    display.setTextSize(1);
    printCentered(tr(S_SETTINGS_TITLE), 385, 70, 400);

    // Volume
    display.setFont(&FreeSans18pt8b);
    printCentered(tr(S_SETTINGS_VOLUME), 300, 140);
    drawButton(btnVolDown, false);
    drawButton(btnVolUp, false);
    // Bars of increasing height between the - and + buttons.
    const int barW = 48, gap = 14, left = 160, bottom = 235;
    for (int i = 0; i < VOLUME_MAX; i++)
    {
        int h = 26 + i * 16;
        int x = left + i * (barW + gap);
        if (i < audioGetVolume())
            display.fillRoundRect(x, bottom - h, barW, h, 6, BLACK);
        else
            display.drawRoundRect(x, bottom - h, barW, h, 6, BLACK);
    }
    display.setFont(&FreeSans12pt8b);
    printCentered(tr(S_VOLUME_HINT), 300, 265);

    // Alarm tune
    display.setFont(&FreeSans18pt8b);
    printCentered(tr(S_ALARM_TUNE), 300, 315);
    drawButton(btnTunePrev, false);
    drawButton(btnTuneNext, false);
    display.drawRoundRect(btnTuneName.x, btnTuneName.y, btnTuneName.w, btnTuneName.h, 12, BLACK);
    char name[32];
    tuneName(tuneIndex, name, sizeof(name));
    if (textWidth(name) > btnTuneName.w - 24)
        display.setFont(&FreeSans12pt8b); // long names get the small font
    printCentered(name, btnTuneName.x + btnTuneName.w / 2, btnTuneName.y + btnTuneName.h / 2 + 10, btnTuneName.w - 12);
    display.setFont(&FreeSans12pt8b);
    printCentered(tr(S_TAP_NAME_TO_LISTEN), 300, 445);

    drawButton(btnScreenDemo, false);
    drawButton(btnSoundDemo, false);

    show(full);
}

void drawLanguageScreen(bool full)
{
    display.clearDisplay();
    display.setTextColor(BLACK);
    display.setFont(&FreeSansBold24pt8b);
    display.setTextSize(1);
    printCentered(tr(S_LANGUAGE_TITLE), 300, 100);
    drawButton(btnLangSv, language == LANG_SV);
    drawButton(btnLangEn, language == LANG_EN);
    drawButton(btnLangDone, false);
    show(full);
}

// Big two-line text: split at the first space, each line drawn at the largest
// size (up to 2x) that fits the screen.
void printShout(const char *text, int16_t y1, int16_t y2)
{
    char line1[64], line2[64];
    const char *space = strchr(text, ' ');
    size_t n = space ? min((size_t)(space - text), sizeof(line1) - 1) : strlen(text);
    memcpy(line1, text, n);
    line1[n] = 0;
    snprintf(line2, sizeof(line2), "%s", space ? space + 1 : "");

    display.setFont(&FreeSansBold24pt8b);
    const char *lines[] = {line1, line2};
    const int16_t ys[] = {y1, y2};
    for (int i = 0; i < 2; i++)
    {
        display.setTextSize(1);
        uint16_t w = textWidth(lines[i]);
        display.setTextSize(w * 2 <= 580 ? 2 : 1);
        printCentered(lines[i], 300, ys[i]);
    }
    display.setTextSize(1);
}

void drawRingingScreen()
{
    display.clearDisplay();
    display.fillScreen(BLACK);
    display.setTextColor(WHITE);
    printShout(tr(S_SHOW_SHOUT), 200, 300);
    display.setFont(&FreeSans18pt8b);
    display.setTextSize(1);
    printCentered(tr(S_TAP_TO_STOP_ALARM), 300, 450);
    display.setTextColor(BLACK);
    display.display();
}

void redraw(bool full)
{
    if (screen == SCREEN_CLOCK)
        drawClockScreen(full);
    else if (screen == SCREEN_SETTINGS)
        drawSettingsScreen(full);
    else
        drawLanguageScreen(full);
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
        if (hit(btnLang, x, y, 10))
        {
            screen = SCREEN_LANGUAGE;
            drawLanguageScreen(false);
            return;
        }
        else if (hit(btnMenu, x, y, 35)) // generous: it's small and in a corner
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
    else if (screen == SCREEN_LANGUAGE)
    {
        uint8_t chosen = language;
        if (hit(btnLangSv, x, y))
            chosen = LANG_SV;
        else if (hit(btnLangEn, x, y))
            chosen = LANG_EN;
        else if (hit(btnLangDone, x, y))
        {
            screen = SCREEN_CLOCK;
            drawClockScreen(false);
            return;
        }
        if (chosen != language)
        {
            setLanguage(chosen);
            drawLanguageScreen(false);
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
        else if (hit(btnTunePrev, x, y) || hit(btnTuneNext, x, y))
        {
            chooseTune(tuneIndex + (hit(btnTuneNext, x, y) ? 1 : -1));
            printStatus();
            drawSettingsScreen(false);
            playTune(tuneText(tuneIndex));
        }
        else if (hit(btnTuneName, x, y))
            playTune(tuneText(tuneIndex));
        else if (hit(btnScreenDemo, x, y))
            runDemo(runScreenDemo);
        else if (hit(btnSoundDemo, x, y))
            runDemo(runSoundDemo);
    }
}

void handleSerial()
{
    static char line[640]; // room for a pasted RTTTL tune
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
        const char *arg = line + 1;
        while (*arg == ' ')
            arg++;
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
        else if (cmd == 'L')
            listTunes();
        else if (cmd == 'N' && sscanf(arg, "%d", &h) == 1 && h >= 0 && h < tuneCount())
        {
            chooseTune(h);
            if (screen == SCREEN_SETTINGS && !ringing)
                drawSettingsScreen(false);
            playTune(tuneText(tuneIndex));
        }
        else if (cmd == 'P' && !ringing)
            playTune(arg);
        else if (cmd == 'C' && !ringing && !*arg)
        {
            customTune = "";
            prefs.remove("custom");
            if (tuneIndex >= tuneCount())
                chooseTune(0);
            Serial.println("Custom tune deleted.");
            if (screen == SCREEN_SETTINGS)
                drawSettingsScreen(false);
        }
        else if (cmd == 'C' && !ringing)
        {
            if (playTune(arg))
            {
                customTune = arg;
                prefs.putString("custom", customTune);
                chooseTune(BUILTIN_TUNE_COUNT);
                Serial.println("Saved as the custom tune and chosen for the alarm.");
                if (screen == SCREEN_SETTINGS)
                    drawSettingsScreen(false);
            }
        }
        else if (cmd == 'I')
            printChipInfo();
        else if (cmd == 'E' && !ringing)
        {
            toggleLanguage();
            redraw(false);
        }
        else if (cmd == 'G' && !ringing)
        {
            screen = (Screen)((screen + 1) % 3);
            redraw(false);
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
            Serial.println("Commands: T HH:MM[:SS] | A HH:MM | V 1-5 | L | N n | P rtttl | C [rtttl] | I | E | G | R | X | D | M | S");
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
    language = prefs.getUChar("lang", LANG_SV);

    audioBegin();
    audioSetVolume(prefs.getUChar("vol", VOLUME_MAX));

    customTune = prefs.getString("custom", "");
    tuneIndex = prefs.getUChar("tune", 0);
    if (tuneIndex >= tuneCount())
        tuneIndex = 0;
    buildAlarmSteps();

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
