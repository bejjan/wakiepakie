// wakiepakie — an alarm clock for a 7-year-old on the Inkplate 4TEMPERA.
//
// The UI follows the Figma design "wakiepakie UI": the clock (E1/E1b) with a
// sleeping head, a toy-box alarm screen (E2), night screens (E3/E4), fun
// settings the child can change herself (G2-G2e), and the wake-up show
// (I1-I6) starring an illustrated parent. See screens_*.cpp and show.cpp.
//
// Serial commands (115200 baud, one per line):
//   T HH:MM[:SS]   set the clock
//   A HH:MM        set the alarm (and switch it on)
//   A on | A off   switch the alarm on or off
//   V n            set the volume (0 off, 1 low, 2 normal)
//   L              list the alarm tunes
//   N n            choose alarm tune n
//   P <rtttl>      play an RTTTL ringtone once (paste one in)
//   C <rtttl>      save an RTTTL ringtone as the "custom" tune and choose it
//   C              (no tune) delete the custom tune
//   I              chip, memory and storage info
//   E              switch language (Swedish / English)
//   G n            go to screen n (see ScreenId in app.h); "G" alone: next screen
//   K              next clock face (Normal, LED, Prickar, Rolig, Analog, Vifta)
//   W x y [ms]     pretend the screen was tapped at x,y (held for ms, for testing holds)
//   F              edge calibration: nested frames to see how much the case hides
//   H              touch test: tap 12 crosses; measures and saves the touch correction
//   J x2 x1 x0 y2 y1 y0  set the touch correction by hand (screen = c2*raw^2 + c1*raw + c0); "J" alone resets it
//   R              start the wake-up show now (for testing)
//   X              stop the show / stop a demo
//   D              screen demo
//   M              sound (music) demo
//   O              check for an update now; "O install" also installs it
//   U <url>        use a test update manifest (e.g. a pre-release); "U" alone: back to the default
//   Y lat lon      try a location for sunrise/sunset until reboot; "Y" alone shows today's times
//   B              fetch the weather now (Kompis's scenery); "B n" forces a condition (0 none, 1 sun,
//                  2 partly, 3 cloudy, 4 fog, 5 rain, 6 snow, 7 thunder, 8 wind), "B -1" back to the real weather
//   Q w [ms]       calibration: play raw pitch setting w (0-127) for ms (default 500)
//   Q batt [clear] the drain measured on battery (and the sleep stats); clear starts over
//   Q sleep [auto|never|always]  light sleep: on battery only (default), never, or on USB too
//   Q prox [s] [normal|wide|high|max]  stream the proximity sensor's readings for s seconds (default 20)
//   Q autolight    the auto light's room reading and front light level
//   Q soft ms      how long a note sounds at low volume (30), to try by ear; until a restart
//   Q shake        pretend the clock was shaken (shake to snooze)
//   Q move [n|now|nap]  wake when moved: what it noticed; n sets the threshold (steps of 31 mg); see moved.h
//   Q air          the air inside (temperature, humidity, pressure)
//   Q air log [start|stop|clear]  a row of the air every 15 minutes: print them, or see airlog.h
//   Q air test n   n gas readings in a row
//   Q shadows n    menus: a full refresh after n turned cells (0 = never)
//   Q taps x y n ms  n taps there, one every ms, for testing quick ones
//   Q theremin [normal|wide|high|max] [smooth] | off  the theremin screen (default: wide, pentatonic)
//   Q sleep test [start]  where the sleeping current goes: armed by start, runs unplugged, then prints
//   + Name [YYYY-]MM-DD  save a birthday (kept on the clock only); "+" alone lists them
//   - Name         remove it
//   # [YYYY-]MM-DD what Kompis says on a date, as if it were today; "#" alone: back to the real date
//   Z              send the frame buffer over serial (debug: screen to PNG)
//   S              print status

#ifndef ARDUINO_INKPLATE4TEMPERA
#error "Select the Soldered Inkplate 4 TEMPERA board."
#endif

#include "airlog.h"
#include "app.h"
#include "screens.h"
#include "indoor.h"
#include "pixel_panel.h"
#include "sun.h"
#include "sprites.h"
#include "weather.h"
#include "greetings.h"
#include "power.h"
#include "proximity.h"
#include "timers.h"
#include "touch_catch.h"
#include "moved.h"
#include "shake.h"
#include "autolight.h"
#include "wave.h"
#include <Preferences.h>

Inkplate display(INKPLATE_1BIT);
Preferences prefs;

// ---- State -----------------------------------------------------------------

uint8_t clockFace = FACE_NORMAL;
uint16_t nightStartMinute = DEFAULT_NIGHT_START_MINUTE;
uint16_t nightEndMinute = DEFAULT_WAKE_MINUTE;
uint8_t duskMinutes = 60, dawnMinutes = 60;
uint8_t cityIndex = DEFAULT_CITY;
float sunLatitude = CITIES[DEFAULT_CITY].latitude, sunLongitude = CITIES[DEFAULT_CITY].longitude;
bool clockAuto = true;
bool setupDone = false;
bool devMode = false;
int8_t devPhase = -1;
uint8_t character = 0; // CharacterId: who wakes her ("Vem väcker?"), Dad by default
bool otaAtNight = false;
uint8_t wildLevel = WILD_SILLY;
bool sunriseLight = true;
bool shakeSnooze = true;
bool autoLight = true;
bool waveLight = true;

const int TUNE_STEPS = 520;
Step alarmSteps[TUNE_STEPS];
int alarmStepCount = 0;
Step tuneSteps[TUNE_STEPS]; // tune previews and pasted tunes
Step previewSteps[8];       // volume preview
int previewStepCount = 0;

uint8_t tuneIndex = 0;
String customTune; // saved from serial with 'C'; empty if none

const Step CLICK_SOUND[] = {{2400, 14}};
const Step MISS_SOUND[] = {{640, 45}};

// ---- Text helpers ------------------------------------------------------------

void printCentered(const char *text, int16_t centerX, int16_t baselineY, int16_t maxWidth)
{
    if (layoutOn())
    {
        LayoutOff off;
        printCentered(text, lay(centerX), lay(baselineY), maxWidth);
        return;
    }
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
    if (layoutOn())
    {
        LayoutOff off;
        printLeft(text, lay(x), lay(baselineY));
        return;
    }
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

unsigned long screenUpdates = 0; // lets tap handling tell whether an action redrew

static bool shownInverted = false, shownDark = false;

bool frameIsInverted()
{
    return shownInverted;
}

void show(bool full)
{
    screenUpdates++;
    // Leaving a screen in grays: a full refresh, or they would stay behind.
    if (kompis2GrayOnPanel() || pxOnPanel())
    {
        full = true;
        kompis2Left();
        pxLeft();
    }
    // At night the screens she opens are white on black; going between light
    // and dark is always a full refresh (a partial one leaves heavy ghosting).
    bool inverted = invertedAtNight(screen);
    if (inverted)
        invertFrame();
    bool dark = inverted || screen == SCR_NIGHT || screen == SCR_TOO_EARLY;
    if (dark != shownDark)
        full = true;
    shownInverted = inverted, shownDark = dark;
    extern unsigned long drawStartedAt;
    unsigned long drawn = millis();
    if (full)
        display.display();
    else
        display.partialUpdate(false, false);
    if (drawn - drawStartedAt > 250) // drawing should take a fraction of the update
        Serial.printf("[%lu] slow draw: %lu ms (screen %d)\n", millis(), drawn - drawStartedAt, screen);
}

// ---- Touch -------------------------------------------------------------------

const TouchCurve TOUCH_IDENTITY = {{0, 1, 0}};
TouchCurve touchX = TOUCH_IDENTITY, touchY = TOUCH_IDENTITY;

static float applyCurve(const TouchCurve &k, float raw)
{
    return (k.c[0] * raw + k.c[1]) * raw + k.c[2];
}

void printTouchCorrection()
{
    Serial.printf("Touch correction: x = %.7f*r^2 + %.5f*r + %.2f, y = %.7f*r^2 + %.5f*r + %.2f\n", touchX.c[0],
                  touchX.c[1], touchX.c[2], touchY.c[0], touchY.c[1], touchY.c[2]);
}

void setTouchCorrection(const TouchCurve &x, const TouchCurve &y)
{
    touchX = x;
    touchY = y;
    prefs.putBytes("touchx", &touchX, sizeof(touchX));
    prefs.putBytes("touchy", &touchY, sizeof(touchY));
    printTouchCorrection();
}

void correctTouch(uint16_t rawX, uint16_t rawY, uint16_t *x, uint16_t *y)
{
    *x = (uint16_t)constrain(lroundf(applyCurve(touchX, rawX)), 0, 599);
    *y = (uint16_t)constrain(lroundf(applyCurve(touchY, rawY)), 0, 599);
}

// Time spent in each loop() step, for "Q sleep" (see timed()).
static const int STEPS = 12;
static const char *stepNames[STEPS];
static uint64_t stepUs[STEPS];

static bool fingerDown = false;
static unsigned long simulatedUntil = 0; // serial "W x y ms" holds

// Taps that came while the panel was busy (touch_catch.h), oldest first.
static const int CAUGHT_MAX = 16;
static CaughtTap caught[CAUGHT_MAX];
static int caughtCount = 0;
static ScreenId caughtOn; // the screen they were meant for
static bool caughtAny = false, caughtDown = false;

static void catchTap(uint16_t x, uint16_t y, bool clicked)
{
    if (caughtCount < CAUGHT_MAX)
        caught[caughtCount++] = {x, y, clicked};
}

static bool takeCaught(CaughtTap *tap)
{
    if (caughtCount && caughtOn != screen)
        caughtCount = 0;
    if (!caughtCount)
        return false;
    *tap = caught[0];
    memmove(caught, caught + 1, --caughtCount * sizeof(caught[0]));
    return true;
}

// Buttons that are pressed many times in a row: the arrows, the keyboard's keys, and the notes in
// the music editor.
static bool isQuick(const Target &t)
{
    return t.repeat || keyboardTypes(t.id) || editorTakes(t.id);
}

#if __has_include(<esp_sleep.h>)
// The task only reads while catching is set; what it saw is handed over when it has let go
// (catchIdle).
static volatile bool catching = false;
static SemaphoreHandle_t catchIdle = nullptr;
static TaskHandle_t catchTaskHandle = nullptr;
static Target catchQuick[MAX_TARGETS]; // the buttons for quick pressing
static int catchQuickCount = 0;

static void catchTask(void *)
{
    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        while (catching)
        {
            if (display.touchscreen.available())
            {
                uint16_t xs[2], ys[2];
                display.i2cLock();
                uint8_t n = display.touchscreen.getData(xs, ys);
                display.i2cUnlock();
                if (n && !caughtDown) // (a finger that was down already isn't a new tap)
                {
                    uint16_t x, y;
                    correctTouch(xs[0], ys[0], &x, &y);
                    bool quick = false;
                    for (int i = 0; i < catchQuickCount && !quick; i++)
                    {
                        const Target &t = catchQuick[i];
                        quick = x >= t.x && x < t.x + t.w && y >= t.y && y < t.y + t.h;
                    }
                    if (quick)
                        audioPlay(CLICK_SOUND, 1, false);
                    catchTap(xs[0], ys[0], quick);
                }
                caughtAny = true;
                caughtDown = n > 0;
            }
            vTaskDelay(pdMS_TO_TICKS(8));
        }
        xSemaphoreGive(catchIdle);
    }
}

TouchCatch::TouchCatch()
{
    if (!catchTaskHandle)
    {
        catchIdle = xSemaphoreCreateBinary();
        xTaskCreatePinnedToCore(catchTask, "touch", 3072, nullptr, 1, &catchTaskHandle, 0);
    }
    if (catching || powerTouchOff() || !catchTaskHandle)
        return;
    if (!caughtAny)
        caughtDown = fingerDown;
    if (caughtOn != screen)
        caughtCount = 0;
    caughtOn = screen;
    // A copy: the redraw starts the list over.
    int count;
    const Target *list = targetList(&count);
    catchQuickCount = 0;
    for (int i = 0; i < count; i++)
        if (isQuick(list[i]))
            catchQuick[catchQuickCount++] = list[i];
    catching = true;
    xTaskNotifyGive(catchTaskHandle);
}

TouchCatch::~TouchCatch()
{
    if (!catching)
        return;
    catching = false;
    xSemaphoreTake(catchIdle, portMAX_DELAY);
}
#else
TouchCatch::TouchCatch() {}
TouchCatch::~TouchCatch() {}
#endif

// Serial "Q taps x y n ms": n taps, one every ms, as if by a finger. Those that are due after a
// redraw came during it.
static int fakeTaps = 0;
static uint16_t fakeX, fakeY;
static unsigned long fakeAt, fakeEvery;

static void fakeTapsTick()
{
    for (; fakeTaps && (long)(millis() - fakeAt) >= 0; fakeTaps--, fakeAt += fakeEvery)
    {
        if (caughtOn != screen)
            caughtCount = 0;
        caughtOn = screen;
        catchTap(fakeX, fakeY, false);
    }
}

static bool tapClicked = false; // the tap from pollTouchRaw() has had its click

static TouchEvent pollTouchRaw(uint16_t *x, uint16_t *y)
{
    fakeTapsTick();
    bool lifted = false;
    if (caughtAny)
    {
        lifted = fingerDown && !caughtDown;
        fingerDown = caughtDown;
        caughtAny = false;
    }
    CaughtTap tap;
    tapClicked = false;
    if (takeCaught(&tap))
    {
        *x = tap.x, *y = tap.y, tapClicked = tap.clicked;
        return TOUCH_DOWN;
    }
    if (lifted)
        return TOUCH_UP;
    // A touch that woke the clock from light sleep came in while the pin
    // belonged to the RTC domain, so the driver's interrupt flag missed it.
    if (powerTouchOff())
        return TOUCH_NONE;
    if (!display.touchscreen.available() && !powerTakeTouchWake())
        return TOUCH_NONE;
    uint16_t xs[2], ys[2];
    uint8_t n = display.touchscreen.getData(xs, ys);
    if (n > 0)
    {
        *x = xs[0];
        *y = ys[0];
        TouchEvent e = fingerDown ? TOUCH_MOVE : TOUCH_DOWN;
        fingerDown = true;
        return e;
    }
    bool was = fingerDown;
    fingerDown = false;
    return was ? TOUCH_UP : TOUCH_NONE;
}

bool touchIsDown()
{
    if (simulatedUntil && (long)(millis() - simulatedUntil) >= 0)
        simulatedUntil = 0;
    return fingerDown || simulatedUntil;
}

bool pollTapRaw(uint16_t *x, uint16_t *y)
{
    return pollTouchRaw(x, y) == TOUCH_DOWN;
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

// ---- Clock -----------------------------------------------------------------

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

static bool isCustomTune(int i)
{
    return i == BUILTIN_TUNE_COUNT;
}

static const Song *ownSong(int i)
{
    int at = i > SONG_TUNE ? songFind(i - SONG_TUNE) : -1;
    return at < 0 ? nullptr : &songs[at];
}

// One of her own songs can wake her once it has some notes.
bool tuneExists(int i)
{
    if (const Song *s = ownSong(i))
        return songNotes(*s) >= SONG_ALARM_NOTES;
    return i >= 0 && (i < BUILTIN_TUNE_COUNT || (isCustomTune(i) && customTune.length()));
}

static int choosableSongs()
{
    int n = 0;
    for (int i = 0; i < songCount; i++)
        n += tuneExists(SONG_TUNE + songs[i].number);
    return n;
}

int tuneCount()
{
    return choosableSongs() + tuneExists(BUILTIN_TUNE_COUNT) + BUILTIN_TUNE_COUNT;
}

// Her own songs, the one added over serial, the built-in ones.
int tuneAt(int position)
{
    for (int i = 0; i < songCount; i++)
        if (tuneExists(SONG_TUNE + songs[i].number) && position-- == 0)
            return SONG_TUNE + songs[i].number;
    if (tuneExists(BUILTIN_TUNE_COUNT) && position-- == 0)
        return BUILTIN_TUNE_COUNT;
    return position;
}

static const char *tuneText(int i) // of those that aren't her own
{
    return i < BUILTIN_TUNE_COUNT ? BUILTIN_TUNES[i] : customTune.c_str();
}

int tuneNotes(int i, Step *out, int max)
{
    const Song *s = ownSong(i);
    return s ? songPlayable(*s, out, max) : parseRtttl(tuneText(i), out, max, nullptr);
}

void tuneName(int i, char *out, size_t size)
{
    if (const Song *s = ownSong(i))
    {
        songName(*s, out, size);
        return;
    }
    const char *t = tuneText(i); // the part of it before the first ':'
    size_t n = 0;
    while (t[n] && t[n] != ':' && n < size - 1)
        n++;
    memcpy(out, t, n);
    out[n] = 0;
}

void buildAlarmSteps()
{
    int n = tuneNotes(tuneIndex, alarmSteps, TUNE_STEPS - 1);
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

bool playSong(const Song &s, bool loop)
{
    audioStop();
    delay(10);
    int n = songPlayable(s, tuneSteps, TUNE_STEPS, loop);
    if (n)
        audioPlay(tuneSteps, n, loop);
    return n;
}

bool playTuneAt(int i)
{
    const Song *s = ownSong(i);
    return s ? playSong(*s) : playTune(tuneText(i));
}

void chooseTune(int i)
{
    tuneIndex = tuneExists(i) ? i : 0;
    prefs.putUChar("tune", tuneIndex);
    buildAlarmSteps();
}

void listTunes()
{
    char name[SONG_NAME_SIZE];
    for (int k = 0; k < tuneCount(); k++)
    {
        int i = tuneAt(k);
        tuneName(i, name, sizeof(name));
        Serial.printf("%c %d  %s%s\n", i == tuneIndex ? '*' : ' ', i, name, isCustomTune(i) ? " (custom)" : i > SONG_TUNE ? " (her own)" : "");
    }
}

// ---- Settings ------------------------------------------------------------------

void setLanguage(uint8_t lang)
{
    language = lang % LANG_COUNT;
    prefs.putUChar("lang", language);
    Serial.printf("Language: %s\n", languageName(language));
}

void setCity(uint8_t index)
{
    cityIndex = index < CITY_COUNT ? index : DEFAULT_CITY;
    sunLatitude = CITIES[cityIndex].latitude;
    sunLongitude = CITIES[cityIndex].longitude;
}

// T10: forget everything (alarm, settings, Wi-Fi, streak, update state) and
// start over with first-time setup. The touch calibration stays: it belongs to
// this screen, not to the person using it.
void factoryReset()
{
    audioStop();
    TouchCurve x = touchX, y = touchY;
    static const char *const NAMESPACES[] = {"wakiewifi", "wakieota", "wakiestreak", "wakiedays", "wakieair", "wakiesongs"};
    for (const char *ns : NAMESPACES)
    {
        Preferences p;
        if (p.begin(ns, false))
        {
            p.clear();
            p.end();
        }
    }
    prefs.clear();
    prefs.putBytes("touchx", &x, sizeof(x));
    prefs.putBytes("touchy", &y, sizeof(y));
    prefs.end();
    Serial.println("Factory reset: restarting into setup");
    Serial.flush();
    delay(100);
    ESP.restart();
}

void saveSettings()
{
    uint8_t list[ALARMS_BYTES];
    prefs.putBytes("alarms", list, alarmsPack(list));
    prefs.putUChar("volume", audioGetVolume());
    prefs.putUChar("face", clockFace);
    prefs.putUChar("wild", wildLevel);
    prefs.putBool("sun", sunriseLight);
    prefs.putBool("shake", shakeSnooze);
    prefs.putBool("autolight", autoLight);
    prefs.putBool("wave", waveLight);
    prefs.putUShort("night", nightStartMinute);
    prefs.putBool("otanight", otaAtNight);
    prefs.putUShort("nightend", nightEndMinute);
    prefs.putUChar("dusk", duskMinutes);
    prefs.putUChar("dawn", dawnMinutes);
    prefs.putUChar("city", cityIndex);
    prefs.putBool("clockauto", clockAuto);
    prefs.putBool("setup", setupDone || setupRehearsing());
    prefs.putUChar("char", character);
    prefs.putBool("dev", devMode);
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
    Serial.printf("Firmware %s; character: %s\n", FW_VERSION, CHARACTER_KEYS[character % CHARACTER_COUNT]);
    static const char *const WIFI[] = {"off", "setup", "connecting", "connected"};
    char ip[24];
    wifiIp(ip, sizeof(ip));
    Serial.printf("Wi-Fi: %s, network %s%s%s, last sync %lu\n", WIFI[wifiState()],
                  wifiHasCredentials() ? "saved" : "not set", ip[0] ? ", IP " : "", ip,
                  (unsigned long)wifiLastSync());
    printTouchCorrection();
    batteryPrintStatus();
    Serial.printf("Updates: manifest %s%s\n", otaManifestUrl(), otaPendingConfirm() ? " (this version not confirmed yet)" : "");
}

void printStatus()
{
    static const char *const WILD[] = {"calm", "silly", "wild"};
    char name[SONG_NAME_SIZE], date[40];
    tuneName(tuneIndex, name, sizeof(name));
    char list[ALARMS_MAX * 20 + 8] = "none";
    for (int i = 0, n = 0; i < alarmCount; i++)
    {
        const Alarm &a = alarms[i];
        char days[8] = "once";
        for (int d = 0; a.days && d < 7; d++)
            days[d] = a.days >> d & 1 ? "MTWTFSS"[d] : '-', days[d + 1] = 0;
        n += snprintf(list + n, sizeof(list) - n, "%s%02d:%02d %s %s", i ? ", " : "", a.hour, a.minute, days, a.on ? "ON" : "OFF");
    }
    display.rtc.getRtcData();
    snprintf(date, sizeof(date), "%s %d %s", weekdayName(display.rtc.getWeekday()), display.rtc.getDay(),
             monthName(display.rtc.getMonth()));
    capitalizeFirst(date);
    Serial.printf("%s %d  ", date, display.rtc.getYear());
    Serial.printf("Time %02d:%02d:%02d  Alarm %s  Volume %s  Tune %s  %s  %s  %s  sunrise %s  shake %s  screen %d%s\n",
                  display.rtc.getHour(), display.rtc.getMinute(), display.rtc.getSecond(), list,
                  volumeName(audioGetVolume()), name, languageName(language),
                  clockFaceName(clockFace), WILD[wildLevel % 3], sunriseLight ? "on" : "off", shakeSnooze ? "on" : "off",
                  screen, showActive() ? "  SHOW" : "");
}

void runDemo(void (*demo)())
{
    audioStop();
    demo();
    audioStop();
    drawScreen(true);
}

// ---- Touch light --------------------------------------------------------------

const uint8_t TOUCH_LIGHT_DAY = 45, TOUCH_LIGHT_NIGHT = 18; // of 63: softer in the dark
// Fading out: the eye sees steps near the top much less than near the bottom, so
// an even drop looked slow, then fast. A cubic ease-out drops quickly first and
// lingers softly at the end.
const unsigned long TOUCH_LIGHT_FADE_MS = 1300, TOUCH_LIGHT_FADE_STEP_MS = 15;
const unsigned long AUTO_LIGHT_STEP_MS = 80; // the auto light changes slowly: 0 to 22 in under two seconds
static unsigned long touchLightUntil = 0, lastFadeStep = 0, fadeStartedAt = 0;
static int touchLightLevel = 0; // the brightness now, while lit or fading (0 = off)
static int fadeFrom = 0;        // the brightness the fade started from
static bool touchLightFading = false;
static unsigned long touchLightFadeMs = TOUCH_LIGHT_FADE_MS; // a tap's fade, or a wave's quicker one

void touchLight()
{
    touchLightFor(TOUCH_LIGHT_MS);
}

// The light on at once (or kept on) for at least ms, then the fade. A tap
// gives it the usual 15 s, a wave by the side sensor a few seconds after the
// hand has gone (wave.cpp).
void touchLightFor(unsigned long ms, unsigned long fadeMs)
{
    if (showActive())
        return; // the sunrise light is in charge
    bool dark = screen == SCR_NIGHT || screen == SCR_TOO_EARLY;
    int target = dark ? TOUCH_LIGHT_NIGHT : TOUCH_LIGHT_DAY;
    touchLightFading = false;
    display.frontlight.setState(true);
    if (touchLightLevel < target)
    {
        // A very quick fade in (about 80 ms) from wherever it is, so the tap still answers at once.
        for (int step = 1; step <= 8; step++)
        {
            display.frontlight.setBrightness(touchLightLevel + (target - touchLightLevel) * step / 8);
            delay(10);
        }
    }
    touchLightLevel = max(touchLightLevel, target);
    display.frontlight.setBrightness(touchLightLevel);
    unsigned long until = millis() + ms;
    if (!touchLightUntil || (long)(until - touchLightUntil) > 0)
    {
        touchLightUntil = until;
        touchLightFadeMs = fadeMs; // whoever keeps it on longest decides how it fades
    }
}

static void touchLightTick()
{
    // First-time setup: the light stays on the whole way through (the phone
    // pages included), at day brightness; after "NU KÖR VI!" the usual 15 s.
    static bool setupLight = false;
    if (!setupDone && !showActive())
    {
        if (!setupLight)
        {
            display.frontlight.setState(true);
            display.frontlight.setBrightness(TOUCH_LIGHT_DAY);
            setupLight = true;
        }
        touchLightUntil = millis() + TOUCH_LIGHT_MS;
        touchLightLevel = TOUCH_LIGHT_DAY;
        return;
    }
    setupLight = false;
    if (showActive() || thereminActive())
    {
        // The sunrise light (or the theremin) is in charge; it switches the light
        // off when it ends, and the auto light (below) comes back from there.
        touchLightUntil = 0;
        touchLightFading = false;
        touchLightLevel = 0;
        return;
    }
    // Auto light (on USB): the level the light rests at, and fades back to.
    int base = autoLightLevel();
    if (touchLightUntil && (long)(millis() - touchLightUntil) >= 0)
    {
        touchLightUntil = 0;
        touchLightFading = touchLightLevel > base; // fade out rather than switch off
        lastFadeStep = fadeStartedAt = millis();
        fadeFrom = touchLightLevel;
    }
    if (touchLightFading && millis() - lastFadeStep >= TOUCH_LIGHT_FADE_STEP_MS)
    {
        lastFadeStep = millis();
        float left = 1.0f - (float)(millis() - fadeStartedAt) / touchLightFadeMs; // 1 -> 0
        int level = left > 0 ? base + (int)ceilf((fadeFrom - base) * left * left * left) : base;
        if (level > base)
        {
            if (level != touchLightLevel)
                display.frontlight.setBrightness(touchLightLevel = level);
        }
        else
        {
            touchLightFading = false;
            touchLightLevel = base;
            if (base > 0)
                display.frontlight.setBrightness(base);
            else
                display.frontlight.setState(false);
        }
    }
    else if (!touchLightUntil && !touchLightFading && touchLightLevel != base &&
             millis() - lastFadeStep >= AUTO_LIGHT_STEP_MS)
    {
        // Resting: follow the auto light, a step at a time (the room changed,
        // it went on or off battery, or the show just ended).
        lastFadeStep = millis();
        touchLightLevel += touchLightLevel < base ? 1 : -1;
        if (touchLightLevel > 0)
        {
            display.frontlight.setState(true);
            display.frontlight.setBrightness(touchLightLevel);
        }
        else
            display.frontlight.setState(false);
    }
    // Keep it on while a finger rests on the screen.
    if (touchLightUntil && touchIsDown())
        touchLightUntil = millis() + TOUCH_LIGHT_MS;
}

// ---- Input -------------------------------------------------------------------
//
// Every tap answers at once: a click, and the button pressed or (on screens that haven't been
// redesigned yet) an outline around it, as a fast partial update; then the action's own redraw. A tap that misses
// every target gets a low "bonk". The wake-up show handles its own taps, apart
// from its snooze button, which answers like the rest.

// How far outside a target a tap still counts for it, for the scatter that
// remains after the touch correction; the closer target wins.
const int16_t TAP_SLOP = 10;
const unsigned long REPEAT_DELAY_MS = 450, REPEAT_EVERY_MS = 120, LONG_PRESS_MS = 2000; // (a redraw takes about 200)
const int REPEAT_ONES = 4; // then minutes and seconds go five at a time

int16_t tapX, tapY;

static uint8_t heldId = T_NONE;
static bool heldRepeats = false;
static int heldSteps = 0; // how many times it has repeated
static unsigned long touchedAt = 0, lastRepeat = 0;
static bool longPressDone = false;

// Quick taps on the arrows and the keyboard: those that are waiting count now, and only the last one,
// which is returned, is left to redraw the screen.
static Target tapsAtOnce(Target t)
{
    CaughtTap tap;
    while (caughtCount && caughtOn == screen)
    {
        uint16_t x, y;
        correctTouch(caught[0].x, caught[0].y, &x, &y);
        const Target *next = targetAt(x, y, TAP_SLOP);
        if (!next || !isQuick(*next) || !takeCaught(&tap))
            break;
        drawsHeld = true;
        onTarget(t.id);
        drawsHeld = false;
        t = *next;
        tapX = x, tapY = y;
    }
    return t;
}

void handleTap(uint16_t x, uint16_t y)
{
    lastInteraction = touchedAt = millis();
    touchLight();
    longPressDone = false;
    heldId = T_NONE;
    heldRepeats = false;
    heldSteps = 0;
    tapX = x, tapY = y;

    const Target *found = targetAt(x, y, TAP_SLOP);
    if (screen == SCR_SHOW)
    {
        // The show's taps are part of the show (its tune keeps playing), except its
        // one button, snooze: that answers like every other button.
        if (found && found->id == T_SHOW_SNOOZE)
        {
            audioPlay(CLICK_SOUND, 1, false);
            drawPressed(*found, BLACK);
            display.partialUpdate(false, true); // keep the panel powered: the snooze screen follows
        }
        showTarget(found ? found->id : T_NONE);
        return;
    }
    if (!found)
    {
        Serial.printf("Miss at X=%d Y=%d\n", x, y);
        audioPlay(MISS_SOUND, 1, false);
        return;
    }
    Target t = *found; // the list is rebuilt by the next draw

    if (!tapClicked && t.id != T_SONG_GRID) // (there it's the note that sounds)
        audioPlay(CLICK_SOUND, 1, false);
    tapClicked = false;
    if (pxOnPanel())
    {
        bool quick = isQuick(t);
        if (quick)
            t = tapsAtOnce(t);
        heldId = t.id;
        heldRepeats = t.repeat;
        lastRepeat = millis();
        if (pxStays(t.id))
        {
            TouchCatch keep;
            pxTap(t.id, quick);
        }
        else
            pxTap(t.id);
        return;
    }
    bool wholeScreen = t.w >= 500 && t.h >= 500;
    // No outline where the answer itself is the feedback, which is then quicker too: the
    // face Kompis makes. Its buttons have a pressed
    // look of their own, like all buttons on the redesigned screens (pxTap() above).
    if (kompis2Press(t.id))
        ;
    else if (!wholeScreen && t.id != T_KOMPIS_AVATAR)
    {
        drawPressed(t, frameIsInverted() ? WHITE : BLACK); // the outline shows on a dark screen too
        display.partialUpdate(false, true); // keep the panel powered: the action's redraw follows right away
    }
    heldId = t.id;
    heldRepeats = t.repeat;

    unsigned long updatesBefore = screenUpdates;
    onTarget(t.id);
    if (screenUpdates == updatesBefore && screen != SCR_SHOW)
        drawScreen(false); // the action didn't redraw: take the outline away
    lastRepeat = millis();
}

void handleTouch()
{
    uint16_t rx, ry;
    TouchEvent e = pollTouchRaw(&rx, &ry);
    if (e == TOUCH_DOWN)
    {
        uint16_t x, y;
        correctTouch(rx, ry, &x, &y);
        Serial.printf("[%lu] Touch X=%d Y=%d (raw %d,%d)\n", millis(), x, y, rx, ry);
        handleTap(x, y);
    }

    bool down = touchIsDown();
    pxTick(down);
    if (!down)
    {
        heldId = T_NONE;
        return;
    }
    unsigned long now = millis();
    if (!longPressDone && now - touchedAt > LONG_PRESS_MS && (screen == SCR_NIGHT || screen == SCR_TOO_EARLY))
    {
        longPressDone = true;
        everydayLongPress();
    }
    if (heldRepeats && heldId != T_NONE && now - touchedAt > REPEAT_DELAY_MS && now - lastRepeat > REPEAT_EVERY_MS)
    {
        lastInteraction = lastRepeat = now;
        audioPlay(CLICK_SOUND, 1, false);
        timeStep = ++heldSteps > REPEAT_ONES ? 5 : 1;
        {
            TouchCatch keep; // it sees the finger lift, too: one tap can't count as holding
            pxHeld();
            onTarget(heldId);
        }
        timeStep = 1;
    }
}

// ---- Serial ------------------------------------------------------------------

static const char *busyWith(); // what keeps the clock from sleeping, below

void handleSerial()
{
    static char line[640]; // room for a pasted RTTTL tune
    static uint16_t len = 0;

    if (Serial.available())
        powerStayAwake(); // someone is typing: no naps that would eat the next line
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
        bool everyday = !showActive();
        bool redraw = false;
        int h, m, s = 0, every;
        if (cmd == 'T' && sscanf(arg, "%d:%d:%d", &h, &m, &s) >= 2)
        {
            display.rtc.setTime(h, m, s);
            redraw = everyday;
        }
        else if (cmd == 'A' && (strcasecmp(arg, "on") == 0 || strcasecmp(arg, "off") == 0))
        {
            if (alarmCount) // the first one
                alarms[0].on = strcasecmp(arg, "on") == 0;
            saveSettings();
            redraw = everyday;
        }
        else if (cmd == 'A' && sscanf(arg, "%d:%d", &h, &m) == 2)
        {
            Alarm a = {(uint8_t)(h % 24), (uint8_t)(m % 60), alarmCount ? alarms[0].days : EVERY_DAY, true};
            alarmChange(0, a); // the first one
            saveSettings();
            redraw = everyday;
        }
        else if (cmd == 'V' && sscanf(arg, "%d", &h) == 1)
        {
            audioSetVolume(h);
            saveSettings();
            audioPlay(previewSteps, previewStepCount, false);
            redraw = everyday;
        }
        else if (cmd == 'L')
            listTunes();
        else if (cmd == 'N' && sscanf(arg, "%d", &h) == 1 && tuneExists(h))
        {
            chooseTune(h);
            playTuneAt(tuneIndex);
            redraw = everyday;
        }
        else if (cmd == 'P' && everyday)
            playTune(arg);
        else if (cmd == 'C' && everyday && !*arg)
        {
            customTune = "";
            prefs.remove("custom");
            if (!tuneExists(tuneIndex))
                chooseTune(0);
            Serial.println("Custom tune deleted.");
            redraw = true;
        }
        else if (cmd == 'C' && everyday)
        {
            if (playTune(arg))
            {
                customTune = arg;
                prefs.putString("custom", customTune);
                chooseTune(BUILTIN_TUNE_COUNT);
                Serial.println("Saved as the custom tune and chosen for the alarm.");
                redraw = true;
            }
        }
        else if (cmd == 'I')
            printChipInfo();
        else if (cmd == 'E' && everyday)
        {
            setLanguage(language + 1);
            redraw = true;
        }
        else if (cmd == 'W')
        {
            int ms = 0;
            if (sscanf(arg, "%d %d %d", &h, &m, &ms) >= 2)
            {
                if (ms > 0)
                    simulatedUntil = millis() + ms;
                handleTap(h, m);
            }
        }
        else if (cmd == 'F' && everyday)
            runDemo(runEdgeTest);
        else if (cmd == 'H' && everyday)
            runDemo(runTouchTest);
        else if (cmd == 'J')
        {
            TouchCurve x, y;
            if (!*arg)
                setTouchCorrection(TOUCH_IDENTITY, TOUCH_IDENTITY);
            else if (sscanf(arg, "%f %f %f %f %f %f", &x.c[0], &x.c[1], &x.c[2], &y.c[0], &y.c[1], &y.c[2]) == 6)
                setTouchCorrection(x, y);
        }
        else if (cmd == 'K' && everyday)
        {
            clockFace = (clockFace + 1) % FACE_COUNT;
            if (clockFace == FACE_DOTS)
                clockFace++; // retired
            saveSettings();
            redraw = true;
        }
        else if (cmd == 'G' && everyday)
        {
            int n;
            ScreenId next = sscanf(arg, "%d", &n) == 1 ? (ScreenId)n : (ScreenId)((screen + 1) % SCR_SHOW);
            if (next < SCR_SHOW)
                goTo(next);
        }
        else if (cmd == 'B')
        {
            int n;
            if (sscanf(arg, "%d", &n) == 1 && n >= -1 && n < COND_COUNT)
            {
                devWeather = n;
                redraw = true;
            }
            else
                weatherRequest();
            Serial.printf("Weather: condition %d (mood %d), %d degrees%s\n", weatherCondition(), weatherMood(),
                          weatherTemperature(),
                          devWeather >= 0 ? " (forced)" : "");
        }
        else if (cmd == 'Y')
        {
            float la, lo;
            if (sscanf(arg, "%f %f", &la, &lo) == 2 && la > -66 && la < 90 && lo > -180 && lo < 180)
            {
                sunLatitude = la, sunLongitude = lo; // debug only: not saved, the city comes back at boot
                redraw = everyday;
            }
            display.rtc.getRtcData();
            SunTimes s = sunTimes(display.rtc.getYear(), display.rtc.getMonth(), display.rtc.getDay(), sunLatitude,
                                  sunLongitude);
            Serial.printf("Location %.2f, %.2f: sunrise %s%02d:%02d, sunset %s%02d:%02d\n", sunLatitude, sunLongitude,
                          s.hasRise ? "" : "(none) ", s.riseMinute / 60, s.riseMinute % 60, s.hasSet ? "" : "(none) ",
                          s.setMinute / 60, s.setMinute % 60);
        }
        else if (cmd == 'O' && everyday)
            otaRequest(strcasecmp(arg, "install") == 0);
        else if (cmd == 'U')
            otaSetManifestUrl(arg);
        else if (cmd == 'Q' && strncasecmp(arg, "batt", 4) == 0)
        {
            batteryDrainPrint(strstr(arg, "clear") != nullptr);
            powerPrint();
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "autolight", 9) == 0)
        {
            autoLightPrint();
            wavePrint();
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "light", 5) == 0)
        {
            // Measuring: the ambient light with the front light at 0, 10, 30 and 63 (does it leak in?).
            static const int LEVELS[] = {0, 10, 30, 63};
            for (int level : LEVELS)
            {
                display.frontlight.setState(level > 0);
                display.frontlight.setBrightness(level);
                delay(300);
                int a = lightRead();
                delay(150);
                int b = lightRead();
                Serial.printf("light: front light %d -> ambient %d, %d\n", level, a, b);
            }
            display.frontlight.setState(false);
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "move", 4) == 0)
        {
            moveCommand(arg + 4);
            continue;
        }
        else if (cmd == 'Q' && sscanf(arg, "soft %d", &h) == 1)
        {
            audioSetSoftMs(max(h, 0)); // "Q soft ms": the length of a note at low volume, until a restart
            Serial.printf("Low volume: notes sound for at most %d ms\n", h);
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "shake", 5) == 0)
        {
            shakeSimulate(); // as if it had been shaken
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "theremin", 8) == 0)
        {
            // "Q theremin [normal|wide|high|max] [smooth]" opens it; "Q theremin off" leaves it.
            char preset[8] = "", glide[8] = "";
            sscanf(arg + 8, "%7s %7s", preset, glide);
            if (!strcasecmp(preset, "off"))
            {
                if (screen == SCR_THEREMIN)
                {
                    goTo(homeScreen());
                    thereminTick();
                }
                continue;
            }
            thereminConfigure(preset, !strcasecmp(glide, "smooth"));
            if (screen == SCR_THEREMIN)
            {
                goTo(homeScreen()); // so it starts again with the new settings
                thereminTick();     // (it stops once it sees the screen was left)
            }
            openTheremin(homeScreen());
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "prox", 4) == 0)
        {
            int n = 20;
            char preset[8] = "";
            sscanf(arg + 4, "%d %7s", &n, preset);
            proxStream(n * 1000UL, preset);
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "sleep", 5) == 0)
        {
            // "Q sleep" stats; "Q sleep auto|never|always" (always: on USB too, for testing).
            const char *m = arg + 5;
            while (*m == ' ')
                m++;
            if (!strncasecmp(m, "test", 4))
            {
                powerTest(strstr(m, "start") != nullptr, strstr(m, "fast") != nullptr);
                continue;
            }
            if (!strcasecmp(m, "auto"))
                powerSetMode(SLEEP_AUTO);
            else if (!strcasecmp(m, "never"))
                powerSetMode(SLEEP_NEVER);
            else if (!strcasecmp(m, "always"))
                powerSetMode(SLEEP_ALWAYS);
            powerPrint();
            Serial.printf("Kept awake by: %s\n", busyWith() ? busyWith() : "nothing here");
            for (int i = 0; i < STEPS && stepNames[i]; i++)
            {
                Serial.printf("  %s %.0f ms", stepNames[i], stepUs[i] / 1000.0);
                stepUs[i] = 0;
            }
            Serial.println();
            continue;
        }
        else if (cmd == 'Q' && strncasecmp(arg, "shadows", 7) == 0)
        {
            // After how many turned cells going to the next menu is a full refresh (0: never).
            if (arg[7])
                pxShadowCells = strtoul(arg + 7, nullptr, 10);
            Serial.printf("Menus: a full refresh after %d cells\n", pxShadowCells);
        }
        else if (cmd == 'Q' && (strncasecmp(arg, "air log", 7) == 0 || strncasecmp(arg, "air test", 8) == 0))
        {
            airLogCommand(arg + 4);
            continue;
        }
        else if (cmd == 'Q' && sscanf(arg, "taps %d %d %d %d", &h, &m, &s, &every) == 4)
        {
            fakeX = h, fakeY = m, fakeTaps = constrain(s, 0, 100), fakeEvery = max(every, 1);
            fakeAt = millis();
        }
        else if (cmd == 'Q' && strncasecmp(arg, "air", 3) == 0)
            indoorPrint();
        else if (cmd == 'Q' && strncasecmp(arg, "stats", 5) == 0)
        {
            audioPrintPitchStats();
            continue;
        }
        else if (cmd == 'Q' && everyday)
        {
            int ms = 500;
            if ((arg[0] == 'f' || arg[0] == 'F') && sscanf(arg + 1, "%d %d", &h, &ms) >= 1)
            {
                // The library's own pitch function, for comparison: "Q f880 500".
                audioStop();
                delay(20);
                display.i2cLock();
                display.buzzer.beepOn(h);
                display.i2cUnlock();
                delay(ms);
                display.i2cLock();
                display.buzzer.beepOff();
                display.i2cUnlock();
                Serial.printf("CAL f%d done\n", h);
            }
            else if (sscanf(arg, "%d %d", &h, &ms) >= 1)
            {
                audioRawTone(h, ms);
                Serial.printf("CAL %d done\n", h);
            }
            continue;
        }
        else if (cmd == 'Z')
        {
            dumpFrame();
            continue; // no status line after the binary frame
        }
        else if (cmd == 'R')
            showStart();
        else if (cmd == 'X')
        {
            if (showActive())
            {
                showStop();
                goTo(homeScreen(), true);
            }
        }
        else if (greetingsCommand(cmd, arg))
            redraw = everyday;
        else if (cmd == 'D' && everyday)
            runDemo(runScreenDemo);
        else if (cmd == 'M' && everyday)
            runDemo(runSoundDemo);
        else if (cmd != 'S')
            Serial.println("Commands: T HH:MM[:SS] | A HH:MM / on / off | V 0-2 | L | N n | P rtttl | C [rtttl] | I | E | "
                           "G [n] | K | + Name date | - Name | # date | W x y [ms] | F | H | J | O [install] | U [url] | R | X | D | M | S");
        if (redraw)
            drawScreen(false);
        printStatus();
    }
}

// ---- Main ------------------------------------------------------------------

void setup()
{
    Serial.begin(115200);
    display.begin();
    display.setTextWrap(false); // a too-long line is cut off, not wrapped onto the screen below
    // No automatic full refresh after N partial updates: it struck at random,
    // often mid-tap, blinking the screen and blocking touches for a second. The
    // clean-ups happen when going home and once an hour on the idle clock
    // (screensTick) instead.
    display.setFullUpdateThreshold(0);
    display.frontlight.setState(false);

    if (!display.touchscreen.init(true))
        Serial.println("Touchscreen init failed");

    prefs.begin("wakiepakie", false);
    uint8_t list[ALARMS_BYTES];
    if (!alarmsUnpack(list, prefs.getBytes("alarms", list, sizeof(list)))) // before that there was one, for every day
        alarmAdd({(uint8_t)(prefs.getUChar("hour", 7) % 24), (uint8_t)(prefs.getUChar("min", 0) % 60), EVERY_DAY,
                  prefs.getBool("on", true)});
    language = prefs.getUChar("lang", LANG_SV);
    clockFace = FACE_KOMPIS; // the only one left (design Update 52), whichever was saved
    wildLevel = prefs.getUChar("wild", WILD_SILLY) % 3;
    sunriseLight = prefs.getBool("sun", true);
    shakeSnooze = prefs.getBool("shake", true);
    autoLight = prefs.getBool("autolight", true);
    waveLight = prefs.getBool("wave", true);
    nightStartMinute = prefs.getUShort("night", DEFAULT_NIGHT_START_MINUTE) % 1440;
    otaAtNight = prefs.getBool("otanight", false);
    nightEndMinute = prefs.getUShort("nightend", DEFAULT_WAKE_MINUTE) % 1440;
    duskMinutes = prefs.getUChar("dusk", 60);
    dawnMinutes = prefs.getUChar("dawn", 60);
    prefs.remove("nightmode"); // "Följ solen" is gone (Update 31)
    setCity(prefs.getUChar("city", DEFAULT_CITY));
    greetingsBegin();
    clockAuto = prefs.getBool("clockauto", true);
    character = prefs.getUChar("char", 0) % CHARACTER_COUNT;
    devMode = prefs.getBool("dev", false);
    // Devices set up before first-time setup existed already have an alarm saved.
    setupDone = prefs.getBool("setup", prefs.isKey("hour"));
    prefs.remove("lat"); // the old serial-set location; places come from CITIES now
    prefs.remove("lon");
    if (prefs.getBytes("touchx", &touchX, sizeof(touchX)) != sizeof(touchX) ||
        prefs.getBytes("touchy", &touchY, sizeof(touchY)) != sizeof(touchY))
        touchX = touchY = TOUCH_IDENTITY;

    audioBegin();
    // "volume" is off / low / normal; before that, "vol" was 1..5 (4 and 5 were loud).
    if (prefs.isKey("volume"))
        audioSetVolume(prefs.getUChar("volume", VOLUME_NORMAL));
    else
        audioSetVolume(prefs.getUChar("vol", 5) >= 4 ? VOLUME_NORMAL : VOLUME_LOW);

    customTune = prefs.getString("custom", "");
    songsLoad();
    tuneIndex = prefs.getUChar("tune", 0);
    if (!tuneExists(tuneIndex))
        tuneIndex = 0;
    buildAlarmSteps();

    static const uint8_t preview[][2] = {{86, 1}, {90, 1}, {93, 2}};
    previewStepCount = buildMelody(previewSteps, 8, preview, 3, 110, 15);

    if (!display.rtc.isSet())
        setRtcFromBuildTime();

    batteryBegin();
    wifiBegin();
    otaBegin();

    Serial.printf("wakiepakie %s started\n", FW_VERSION);
    printStatus();

    static const Step hello[] = {{1319, 60}};
    audioPlay(hello, 1, false);

    screen = homeScreen();
    goTo(screen, true);
}

// Reports any part of the loop that keeps the clock from reading the touch
// screen for a while (taps then wait or get lost).
static void timed(const char *what, void (*step)())
{
    static int n = 0;
    int i = 0;
    while (i < n && stepNames[i] != what)
        i++;
    if (i == n && n < STEPS)
        stepNames[n++] = what;
    unsigned long us = micros();
    unsigned long t0 = millis();
    step();
    if (i < STEPS)
        stepUs[i] += micros() - us;
    unsigned long took = millis() - t0;
    if (took > 400)
        Serial.printf("[%lu] busy %lu ms in %s (screen %d)\n", millis(), took, what, screen);
}

// Nothing going on that needs the processor between the once-a-second checks:
// the clock or night screen, untouched for a few seconds, no light, sound,
// show or Wi-Fi. Other screens stay awake; they go home after two idle minutes.
static const char *busyWith() // nullptr: nothing
{
    if (!setupDone || (screen != SCR_CLOCK && screen != SCR_NIGHT))
        return "a screen that isn't the clock";
    if (showActive() || audioBusy())
        return "a show or sound";
    if (touchIsDown() || millis() - lastInteraction < 5000)
        return "touch";
    if (touchLightUntil || touchLightFading || touchLightLevel > 0)
        return "the front light";
    if (airLogReading())
        return "the air log";
    return wifiState() == WIFI_IDLE ? nullptr : "Wi-Fi";
}

void loop()
{
    timed("serial", handleSerial);
    timed("touch", handleTouch);
    timed("screens", screensTick);
    timed("wifi", wifiTick);
    timed("ota", otaTick);
    timed("weather", weatherTick);
    timed("battery", batteryDrainTick);
    timed("air log", airLogTick);
    timed("wave", waveTick);
    timed("moved", moveTick);
    timed("autolight", autoLightTick);
    timed("light", touchLightTick);
    powerSleepIfIdle(!busyWith());
}
