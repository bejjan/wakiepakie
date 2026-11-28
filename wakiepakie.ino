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
//   A on | A off   switch the alarm on or off
//   V n            set the volume (1-5)
//   L              list the alarm tunes
//   N n            choose alarm tune n
//   P <rtttl>      play an RTTTL ringtone once (paste one in)
//   C <rtttl>      save an RTTTL ringtone as the "custom" tune and choose it
//   C              (no tune) delete the custom tune
//   I              chip, memory and storage info
//   E              switch language (Swedish / English)
//   G              go to the next screen (clock -> settings -> language)
//   K              switch clock face (digital / analog)
//   W x y          pretend the screen was tapped at x,y (for testing)
//   F              edge calibration: nested frames to see how much the case hides
//   H              touch test: tap 12 crosses; measures and saves the touch correction
//   J ax bx ay by  set the touch correction by hand (screen = a * raw + b); "J" alone resets it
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

enum ClockStyle : uint8_t
{
    CLOCK_DIGITAL,
    CLOCK_ANALOG,
};
uint8_t clockStyle = CLOCK_DIGITAL;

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
Button btnMenu = {SAFE_MAX - 76, SAFE_MIN, 76, 66, "", -1};
Button btnHourDown = {SAFE_MIN, 494, 98, 78, nullptr, S_HOUR_DOWN};
Button btnHourUp = {132, 494, 98, 78, nullptr, S_HOUR_UP};
Button btnMinDown = {246, 494, 98, 78, nullptr, S_MIN_DOWN};
Button btnMinUp = {354, 494, 98, 78, nullptr, S_MIN_UP};
Button btnToggle = {468, 494, SAFE_MAX - 468, 78, nullptr, S_COMMON_ON};

// Settings screen
// One row per setting: label on the left (x 34), control from x 225.
Button btnBack = {SAFE_MIN, SAFE_MIN, 150, 62, nullptr, S_BACK};
Button btnVolDown = {225, 95, 70, 70, "-", -1};
Button btnVolUp = {SAFE_MAX - 70, 95, 70, 70, "+", -1};
Button btnTunePrev = {225, 180, 55, 70, "<", -1};
Button btnTuneName = {288, 180, SAFE_MAX - 50 - 8 - 288, 70, "", -1};
Button btnTuneNext = {SAFE_MAX - 50, 180, 50, 70, ">", -1};
Button btnClockDigital = {225, 265, 168, 70, nullptr, S_CLOCK_DIGITAL};
Button btnClockAnalog = {402, 265, SAFE_MAX - 402, 70, nullptr, S_CLOCK_ANALOG};
Button btnLanguage = {225, 350, SAFE_MAX - 225, 70, "", -1}; // label: current language
Button btnScreenDemo = {SAFE_MIN + 6, 450, 260, 80, nullptr, S_SETTINGS_SCREEN_DEMO};
Button btnSoundDemo = {SAFE_MAX - 6 - 260, 450, 260, 80, nullptr, S_SETTINGS_SOUND_DEMO};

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

void printLeft(const char *text, int16_t x, int16_t baselineY)
{
    char latin1[128];
    utf8ToLatin1(text, latin1, sizeof(latin1));
    display.setCursor(x, baselineY);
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
    int16_t baselineDrop = 12;
    if (textWidth(label) > b.w - 24)
    {
        display.setFont(&FreeSans12pt8b); // long labels get the small font
        baselineDrop = 8;
    }
    printCentered(label, b.x + b.w / 2, b.y + b.h / 2 + baselineDrop, b.w - 12);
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

// ---- Touch correction ------------------------------------------------------

float touchAx = 1, touchBx = 0, touchAy = 1, touchBy = 0;

void setTouchCorrection(float ax, float bx, float ay, float by)
{
    touchAx = ax, touchBx = bx, touchAy = ay, touchBy = by;
    prefs.putFloat("tax", ax);
    prefs.putFloat("tbx", bx);
    prefs.putFloat("tay", ay);
    prefs.putFloat("tby", by);
    Serial.printf("Touch correction: x = %.4f * raw + %.1f, y = %.4f * raw + %.1f\n", ax, bx, ay, by);
}

void correctTouch(uint16_t rawX, uint16_t rawY, uint16_t *x, uint16_t *y)
{
    float cx = touchAx * rawX + touchBx, cy = touchAy * rawY + touchBy;
    *x = (uint16_t)constrain(lroundf(cx), 0, 599);
    *y = (uint16_t)constrain(lroundf(cy), 0, 599);
}

bool pollTap(uint16_t *x, uint16_t *y)
{
    uint16_t rx, ry;
    if (!pollTapRaw(&rx, &ry))
        return false;
    correctTouch(rx, ry, x, y);
    Serial.printf("Touch X=%d Y=%d (raw %d,%d)\n", *x, *y, rx, ry);
    return true;
}

bool pollTapRaw(uint16_t *x, uint16_t *y)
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
    Serial.printf("Touch correction: x = %.4f * raw + %.1f, y = %.4f * raw + %.1f\n", touchAx, touchBx, touchAy,
                  touchBy);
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

void setClockStyle(uint8_t style)
{
    clockStyle = style == CLOCK_ANALOG ? CLOCK_ANALOG : CLOCK_DIGITAL;
    prefs.putUChar("clock", clockStyle);
    Serial.printf("Clock: %s\n", clockStyle == CLOCK_ANALOG ? "analog" : "digital");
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

unsigned long screenUpdates = 0; // lets tap handling tell whether an action redrew

void show(bool full)
{
    screenUpdates++;
    if (full)
        display.display();
    else
        display.partialUpdate(false, false);
}

// ---- Analog clock ----------------------------------------------------------

const int DIAL_CX = 300, DIAL_CY = 290, DIAL_R = 170;

// A line w pixels thick with round ends.
void fillThickLine(float x0, float y0, float x1, float y1, float w)
{
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f)
        return;
    float nx = -dy / len * w / 2, ny = dx / len * w / 2;
    display.fillTriangle(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, BLACK);
    display.fillTriangle(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, BLACK);
    display.fillCircle(x0, y0, w / 2, BLACK);
    display.fillCircle(x1, y1, w / 2, BLACK);
}

// Point at angle a (degrees clockwise from 12 o'clock) and radius r.
void dialPoint(float a, float r, float *x, float *y)
{
    float rad = (a - 90) * DEG_TO_RAD;
    *x = DIAL_CX + r * cosf(rad);
    *y = DIAL_CY + r * sinf(rad);
}

void drawSun(float cx, float cy)
{
    display.fillCircle(cx, cy, 11, BLACK);
    for (int i = 0; i < 8; i++)
    {
        float a = i * 45 * DEG_TO_RAD;
        fillThickLine(cx + 16 * cosf(a), cy + 16 * sinf(a), cx + 23 * cosf(a), cy + 23 * sinf(a), 4);
    }
}

void drawAnalogDial(int hour, int minute)
{
    // Rim
    for (int i = 0; i < 4; i++)
        display.drawCircle(DIAL_CX, DIAL_CY, DIAL_R - i, BLACK);

    // Ticks: every minute, heavier on the hours.
    for (int i = 0; i < 60; i++)
    {
        float x0, y0, x1, y1;
        bool hourTick = i % 5 == 0;
        dialPoint(i * 6, DIAL_R - (hourTick ? 18 : 10), &x0, &y0);
        dialPoint(i * 6, DIAL_R - 5, &x1, &y1);
        fillThickLine(x0, y0, x1, y1, hourTick ? 5 : 2);
    }

    // Numbers 1-12; while the alarm is on, a sun replaces the alarm hour's
    // number ("when the short hand points at the sun, you can get up").
    int sunHour = alarmHour % 12 == 0 ? 12 : alarmHour % 12;
    display.setFont(&FreeSans18pt8b);
    display.setTextSize(1);
    for (int n = 1; n <= 12; n++)
    {
        float x, y;
        dialPoint(n * 30, DIAL_R - 45, &x, &y);
        if (alarmEnabled && n == sunHour)
            drawSun(x, y);
        else
        {
            char num[3];
            snprintf(num, sizeof(num), "%d", n);
            printCentered(num, x, y + 12); // baseline: about half the digit height below centre
        }
    }

    // Hands (no second hand: the minute hand moves once a minute).
    float hx, hy, mx, my, tx, ty;
    float hourAngle = (hour % 12 + minute / 60.0f) * 30;
    float minuteAngle = minute * 6;
    dialPoint(hourAngle, 90, &hx, &hy);
    dialPoint(hourAngle + 180, 14, &tx, &ty);
    fillThickLine(tx, ty, hx, hy, 13);
    dialPoint(minuteAngle, 138, &mx, &my);
    dialPoint(minuteAngle + 180, 18, &tx, &ty);
    fillThickLine(tx, ty, mx, my, 7);

    // Hub
    display.fillCircle(DIAL_CX, DIAL_CY, 10, BLACK);
    display.fillCircle(DIAL_CX, DIAL_CY, 3, WHITE);
}

void drawClockScreen(bool full)
{
    display.rtc.getRtcData();
    char buf[32];

    display.clearDisplay();
    display.setTextColor(BLACK);

    drawMenuButton(btnMenu);

    char date[40];
    snprintf(date, sizeof(date), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
             monthName(display.rtc.getMonth()));
    capitalizeFirst(date);

    if (clockStyle == CLOCK_ANALOG)
    {
        // Date top left, dial in the middle, alarm on one line under it.
        display.setFont(&FreeSans18pt8b);
        display.setTextSize(1);
        printLeft(date, SAFE_MIN + 4, SAFE_MIN + 34);
        drawAnalogDial(display.rtc.getHour(), display.rtc.getMinute());
        snprintf(buf, sizeof(buf), "%s %02d:%02d", tr(S_ALARM_TITLE), alarmHour, alarmMinute);
        display.setFont(&FreeSans18pt8b);
        printCentered(buf, 300, 486);
    }
    else
    {
        // Big clock
        display.setFont(&FreeSansBold24pt8b);
        display.setTextSize(4);
        snprintf(buf, sizeof(buf), "%02d:%02d", display.rtc.getHour(), display.rtc.getMinute());
        printCentered(buf, 300, 250);

        // Date
        display.setFont(&FreeSans18pt8b);
        display.setTextSize(1);
        printCentered(date, 300, 320);

        // Divider
        display.fillRect(40, 370, 520, 3, BLACK);

        // Alarm
        display.setFont(&FreeSans12pt8b);
        printCentered(tr(S_ALARM_TITLE), 300, 410);
        display.setFont(&FreeSansBold24pt8b);
        snprintf(buf, sizeof(buf), "%02d:%02d", alarmHour, alarmMinute);
        printCentered(buf, 300, 470);
    }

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
    printCentered(tr(S_SETTINGS_TITLE), 385, 68, 360);

    // Row labels
    display.setFont(&FreeSans12pt8b);
    const int16_t labelX = SAFE_MIN + 10;
    printLeft(tr(S_SETTINGS_VOLUME), labelX, btnVolDown.y + 43);
    printLeft(tr(S_ALARM_TUNE), labelX, btnTuneName.y + 43);
    printLeft(tr(S_SETTINGS_CLOCK), labelX, btnClockDigital.y + 43);
    printLeft(tr(S_SETTINGS_LANGUAGE), labelX, btnLanguage.y + 43);

    // Volume: - [bars] +
    drawButton(btnVolDown, false);
    drawButton(btnVolUp, false);
    const int barW = 30, gap = 7, left = 308, bottom = btnVolDown.y + 62;
    for (int i = 0; i < VOLUME_MAX; i++)
    {
        int h = 18 + i * 11;
        int x = left + i * (barW + gap);
        if (i < audioGetVolume())
            display.fillRoundRect(x, bottom - h, barW, h, 5, BLACK);
        else
            display.drawRoundRect(x, bottom - h, barW, h, 5, BLACK);
    }

    // Alarm tune: < name >  (tap the name to listen)
    drawButton(btnTunePrev, false);
    drawButton(btnTuneNext, false);
    static char tuneLabel[32];
    tuneName(tuneIndex, tuneLabel, sizeof(tuneLabel));
    btnTuneName.label = tuneLabel;
    drawButton(btnTuneName, false);

    // Clock: Digital | Analog
    drawButton(btnClockDigital, clockStyle == CLOCK_DIGITAL);
    drawButton(btnClockAnalog, clockStyle == CLOCK_ANALOG);

    // Language: opens the language list
    static char languageLabel[40];
    snprintf(languageLabel, sizeof(languageLabel), "%s  >", languageName(language));
    btnLanguage.label = languageLabel;
    drawButton(btnLanguage, false);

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
        display.setTextSize(w * 2 <= SAFE_WIDTH ? 2 : 1);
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

// ---- Tap feedback ----------------------------------------------------------
//
// Every tap answers at once: a click and the button drawn inverted (a fast
// partial update), then the action's own redraw. A tap that misses every
// button gets a low "bonk", so a miss is never mistaken for a frozen screen.

const Step CLICK_SOUND[] = {{2400, 14}};
const Step MISS_SOUND[] = {{640, 45}};

const Button *const CLOCK_BUTTONS[] = {&btnMenu, &btnHourDown, &btnHourUp, &btnMinDown, &btnMinUp, &btnToggle};
const Button *const SETTINGS_BUTTONS[] = {&btnBack,         &btnVolDown,     &btnVolUp,    &btnTunePrev,
                                          &btnTuneName,     &btnTuneNext,    &btnClockDigital, &btnClockAnalog,
                                          &btnLanguage,     &btnScreenDemo,  &btnSoundDemo};
const Button *const LANGUAGE_BUTTONS[] = {&btnLangSv, &btnLangEn, &btnLangDone};

// How far outside a button a tap still counts for it, for the remaining
// scatter once the touch correction is applied (about 8 px on average, up to
// ~20). When two buttons are near, the closer one wins. Kept well under the
// 15 px gaps between Settings rows' halves, so rows don't steal each other's
// taps. Misses are logged with their position.
const int16_t TAP_SLOP = 10;

// Distance from (x, y) to the button's rectangle; 0 inside it.
int distanceTo(const Button &b, int x, int y)
{
    int dx = x < b.x ? b.x - x : (x >= b.x + b.w ? x - (b.x + b.w - 1) : 0);
    int dy = y < b.y ? b.y - y : (y >= b.y + b.h ? y - (b.y + b.h - 1) : 0);
    return dx > dy ? dx : dy;
}

const Button *buttonAt(uint16_t x, uint16_t y)
{
    const Button *const *list;
    size_t n;
    if (screen == SCREEN_CLOCK)
        list = CLOCK_BUTTONS, n = sizeof(CLOCK_BUTTONS) / sizeof(*CLOCK_BUTTONS);
    else if (screen == SCREEN_SETTINGS)
        list = SETTINGS_BUTTONS, n = sizeof(SETTINGS_BUTTONS) / sizeof(*SETTINGS_BUTTONS);
    else
        list = LANGUAGE_BUTTONS, n = sizeof(LANGUAGE_BUTTONS) / sizeof(*LANGUAGE_BUTTONS);

    const Button *best = nullptr;
    int bestDistance = 1 << 30;
    for (size_t i = 0; i < n; i++)
    {
        int slop = list[i] == &btnMenu ? 25 : TAP_SLOP; // the menu button is small and in a corner
        int d = distanceTo(*list[i], x, y);
        if (d <= slop && d < bestDistance)
        {
            best = list[i];
            bestDistance = d;
        }
    }
    if (best && bestDistance > 0)
        Serial.printf("Tap %d px outside a button, counted for it\n", bestDistance);
    return best;
}

// Whether a button is currently drawn filled (selected / on).
bool isFilled(const Button *b)
{
    return (b == &btnToggle && alarmEnabled) || (b == &btnClockDigital && clockStyle == CLOCK_DIGITAL) ||
           (b == &btnClockAnalog && clockStyle == CLOCK_ANALOG) || (b == &btnLangSv && language == LANG_SV) ||
           (b == &btnLangEn && language == LANG_EN);
}

void showPressed(const Button *b)
{
    audioPlay(CLICK_SOUND, 1, false);
    if (b == &btnMenu)
    {
        display.fillRoundRect(b->x, b->y, b->w, b->h, 12, BLACK);
        for (int i = 0; i < 3; i++)
            display.fillRoundRect(b->x + 17, b->y + 18 + i * 14, b->w - 34, 6, 3, WHITE);
    }
    else
    {
        display.fillRoundRect(b->x, b->y, b->w, b->h, 12, WHITE);
        drawButton(*b, !isFilled(b));
    }
    display.partialUpdate(false, true); // keep the panel powered: the action's redraw follows right away
}

void handleTouch()
{
    uint16_t x, y;
    if (pollTap(&x, &y))
        handleTap(x, y);
}

void handleTap(uint16_t x, uint16_t y)
{
    if (ringing)
    {
        stopRinging();
        return;
    }

    const Button *pressed = buttonAt(x, y);
    if (!pressed)
    {
        Serial.printf("Miss at X=%d Y=%d\n", x, y);
        audioPlay(MISS_SOUND, 1, false);
        return;
    }
    unsigned long t = millis();
    showPressed(pressed);
    Serial.printf("Pressed feedback in %lu ms\n", millis() - t);

    unsigned long updatesBefore = screenUpdates;
    actOnTap(pressed);
    if (screenUpdates == updatesBefore && !ringing)
        redraw(false); // the action didn't redraw: put the button back
}

// Runs the action for a tapped button.
void actOnTap(const Button *b)
{
    if (screen == SCREEN_CLOCK)
    {
        bool changed = true;
        if (b == &btnMenu)
        {
            screen = SCREEN_SETTINGS;
            drawSettingsScreen(false);
            return;
        }
        else if (b == &btnHourDown)
            alarmHour = (alarmHour + 23) % 24;
        else if (b == &btnHourUp)
            alarmHour = (alarmHour + 1) % 24;
        else if (b == &btnMinDown)
            alarmMinute = (alarmMinute + 55) % 60; // 5-minute steps
        else if (b == &btnMinUp)
            alarmMinute = (alarmMinute + 5) % 60;
        else if (b == &btnToggle)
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
        if (b == &btnLangSv)
            chosen = LANG_SV;
        else if (b == &btnLangEn)
            chosen = LANG_EN;
        else if (b == &btnLangDone)
        {
            screen = SCREEN_SETTINGS;
            drawSettingsScreen(false);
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
        if (b == &btnBack)
        {
            screen = SCREEN_CLOCK;
            drawClockScreen(false);
        }
        else if (b == &btnVolDown)
            changeVolume(-1);
        else if (b == &btnVolUp)
            changeVolume(+1);
        else if (b == &btnTunePrev || b == &btnTuneNext)
        {
            chooseTune(tuneIndex + (b == &btnTuneNext ? 1 : -1));
            printStatus();
            drawSettingsScreen(false);
            playTune(tuneText(tuneIndex));
        }
        else if (b == &btnTuneName)
            playTune(tuneText(tuneIndex));
        else if (b == &btnClockDigital || b == &btnClockAnalog)
        {
            setClockStyle(b == &btnClockAnalog ? CLOCK_ANALOG : CLOCK_DIGITAL);
            drawSettingsScreen(false);
        }
        else if (b == &btnLanguage)
        {
            screen = SCREEN_LANGUAGE;
            drawLanguageScreen(false);
        }
        else if (b == &btnScreenDemo)
            runDemo(runScreenDemo);
        else if (b == &btnSoundDemo)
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
        else if (cmd == 'A' && (strcasecmp(arg, "on") == 0 || strcasecmp(arg, "off") == 0))
        {
            alarmEnabled = strcasecmp(arg, "on") == 0;
            saveSettings();
            if (!ringing && screen == SCREEN_CLOCK)
                drawClockScreen(false);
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
        else if (cmd == 'W' && sscanf(arg, "%d %d", &h, &m) == 2)
            handleTap(h, m);
        else if (cmd == 'F' && !ringing)
            runDemo(runEdgeTest);
        else if (cmd == 'H' && !ringing)
            runDemo(runTouchTest);
        else if (cmd == 'J')
        {
            float ax, bx, ay, by;
            if (!*arg)
                setTouchCorrection(1, 0, 1, 0);
            else if (sscanf(arg, "%f %f %f %f", &ax, &bx, &ay, &by) == 4)
                setTouchCorrection(ax, bx, ay, by);
        }
        else if (cmd == 'K' && !ringing)
        {
            setClockStyle(clockStyle == CLOCK_ANALOG ? CLOCK_DIGITAL : CLOCK_ANALOG);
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
            Serial.println("Commands: T HH:MM[:SS] | A HH:MM / on / off | V 1-5 | L | N n | P rtttl | C [rtttl] | I | E | G | K | W x y | F | H | J | R | X | D | M | S");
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
    touchAx = prefs.getFloat("tax", 1);
    touchBx = prefs.getFloat("tbx", 0);
    touchAy = prefs.getFloat("tay", 1);
    touchBy = prefs.getFloat("tby", 0);
    clockStyle = prefs.getUChar("clock", CLOCK_DIGITAL);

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
