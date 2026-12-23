// Shared declarations for the wakiepakie sketch.
#pragma once

#include "Inkplate.h"
#include "rtttl.h"
#include "songs.h"
#include "strings.h"
#include "text.h"
#include "faces.h"
#include "bigfont.h"
#include "battery.h"
#include "ui.h"
#include "wifi.h"
#include "ota.h"

// Shown on the update page; the future OTA manifest compares against it.
#define FW_VERSION "0.9.0"

extern Inkplate display;

// Fonts live in fonts.cpp so each one is compiled once.
extern const GFXfont FreeSansBold18pt8b;
extern const GFXfont FreeSansBold24pt8b;
extern const GFXfont FreeSans18pt8b;
extern const GFXfont FreeSans12pt8b;
extern const GFXfont PixelTitle; // Born2bSporty 4x: the outlined screen titles

// ---- UI helpers (wakiepakie.ino) -------------------------------------------

// The case's frame covers the outermost pixels of the 600x600 panel, so keep
// everything at least this far from every edge. Measure it with the serial
// 'F' command (edge calibration screen).
const int16_t SAFE_MARGIN = 32;   // padding at every edge (design Update 24; was 24)
const int16_t LAYOUT_MARGIN = 24; // the margin the screens' coordinates were written for (see lay())
const int16_t SAFE_MIN = SAFE_MARGIN;       // first usable pixel (x or y)
const int16_t SAFE_MAX = 600 - SAFE_MARGIN; // first pixel past the usable area
const int16_t SAFE_WIDTH = SAFE_MAX - SAFE_MIN;

// Text is UTF-8 and is converted for the Latin-1 fonts. Logs a warning on
// serial when it is wider than maxWidth, so overflowing translations show up.
void printCentered(const char *text, int16_t centerX, int16_t baselineY, int16_t maxWidth = SAFE_WIDTH);
void printLeft(const char *text, int16_t x, int16_t baselineY);
uint16_t textWidth(const char *text); // in the current font
// Cuts text to fit maxWidth in the current font, ending it with "..." if cut.

// Sends the frame buffer to the panel: partial update, or a full refresh.
void show(bool full);

// Returns true once per finger-down, with the touch position in screen
// coordinates (the saved touch correction applied).
bool pollTap(uint16_t *x, uint16_t *y);
// Same, but the touch controller's own coordinates, uncorrected.
bool pollTapRaw(uint16_t *x, uint16_t *y);
// Whether a finger is on the screen right now.
bool touchIsDown();

enum TouchEvent : uint8_t
{
    TOUCH_NONE,
    TOUCH_DOWN,
    TOUCH_MOVE,
    TOUCH_UP,
};

// The touch controller's grid doesn't line up exactly with the display's
// (measured: ~55 px low at the top edge, ~20 px left at the left edge, less
// towards the middle), so taps are corrected per axis with a gentle curve:
// screen = c[0] * raw^2 + c[1] * raw + c[2]. The touch test (serial 'H')
// measures this and saves it.
struct TouchCurve
{
    float c[3];
};
void setTouchCorrection(const TouchCurve &x, const TouchCurve &y);
void correctTouch(uint16_t rawX, uint16_t rawY, uint16_t *x, uint16_t *y);

// For long-running demos: true when the screen was tapped or 'x' arrived on serial.
bool demoShouldStop();

// ---- Audio (audio.cpp) -----------------------------------------------------

// The "Volym" setting: off (silent), low (the tone pulsed: quieter, a little buzzy)
// or normal (the tone as it is). See audio.cpp.
const uint8_t VOLUME_OFF = 0, VOLUME_LOW = 1, VOLUME_NORMAL = 2;
const char *volumeName(uint8_t v); // "Av", "Låg", "Normal"

void audioBegin();
void audioRawTone(uint8_t wiper, uint16_t ms); // calibration: one raw pitch setting
void audioHoldTone(uint16_t hz);                 // the theremin: hold a pitch until the next call (0 = silent)
void buzzerSetWiper(uint8_t value);              // framedump.cpp: the buzzer's own digipot, 0-127
uint8_t pitchSetting(uint16_t hz);               // the digipot setting for a frequency (measured curve)
int buzzerReadWiper();                           // framedump.cpp: read the setting back, -1 on error
void audioPrintPitchStats();                     // serial: how pitch writes are going
void audioSetVolume(uint8_t level); // VOLUME_OFF..VOLUME_NORMAL
uint8_t audioGetVolume();
void audioSetSoftMs(uint16_t ms); // how long a note sounds at low volume (to try by ear; not saved)

// Play a sequence in the background. The steps must stay valid while playing.
void audioPlay(const Step *steps, int count, bool loop);
void audioStop();
bool audioBusy();
// Is this sequence playing? Which of its steps, and for how many ms (either may be null).
bool audioPosition(const Step *steps, int *step, unsigned long *into);

// Blocks until the sequence is done; returns false if demoShouldStop() fired.
bool audioPlayAndWait(const Step *steps, int count);

uint16_t noteHz(uint8_t midi);

// Note lists are {midi note, length in eighths}; midi 0 is a rest.
int buildMelody(Step *out, int max, const uint8_t (*notes)[2], int count, uint16_t eighthMs, uint16_t gapMs);

// ---- App state (wakiepakie.ino) ----------------------------------------------

// The idle clock's face (picker: Settings -> Klocka).
enum ClockFace : uint8_t
{
    FACE_NORMAL,
    FACE_LED,
    FACE_DOTS, // retired ("Prickar", Update 33): kept so saved numbers still mean the same; shown as Normal
    FACE_FUN,  // "Rolig", outlined bouncing digits
    FACE_ANALOG,
    FACE_VIFTA, // analog, the parent's arms are the hands
    FACE_KOMPIS, // the character in the middle, like the night screen (design Update 39); the default
    FACE_COUNT,
};

// "Hur vild?": how far the wake-up show escalates.
enum WildLevel : uint8_t
{
    WILD_CALM,
    WILD_SILLY,
    WILD_WILD,
};

extern uint8_t clockFace;
extern uint16_t nightStartMinute; // "Egen tid": minute of the day night mode starts (default 19:30)

extern uint16_t nightEndMinute;      // night ends here (or at the alarm, if that comes first)
extern uint8_t duskMinutes, dawnMinutes; // the dusk / dawn phases before and after the night (0 = off)
extern uint8_t cityIndex; // CITIES[], sets sunrise/sunset
extern bool clockAuto;    // set the clock over Wi-Fi (NTP); off = manual time, never overwritten
extern bool setupDone;   // the first-time setup has been completed
extern bool devMode;     // developer mode: a DEV button on the home screen opens the developer tools
extern int8_t devPhase;  // developer tools: force the time of day (a DayPhase), -1 = auto; not saved

// Erases every setting, Wi-Fi and the streak, then restarts into the first-time setup.
void factoryReset();
extern bool otaAtNight;           // "Uppdatera automatiskt på natten" (stored; OTA not built yet)
extern uint8_t wildLevel;
extern bool sunriseLight;
extern bool shakeSnooze; // shaking the clock snoozes the alarm (shake.cpp)
extern bool autoLight;   // on USB, the front light follows the room (autolight.cpp)
extern bool waveLight;   // a hand by the side sensor turns the light on (wave.cpp)
void touchLightFor(unsigned long ms, unsigned long fadeMs = 1300); // the light on at once for at least ms, then a fade
bool thereminActive();   // theremin.cpp: the theremin screen has the side sensor
// The alarm's tune: a built-in one, then the one added over serial, or SONG_TUNE + the number of
// one of her own songs, which stays the same when others are deleted.
extern uint8_t tuneIndex;
const int SONG_TUNE = 200;
extern Step tuneSteps[]; // what playTune() and playSong() play
extern Step alarmSteps[];
extern int alarmStepCount;
extern Step previewSteps[];
extern int previewStepCount;

// The frontlight comes on with a touch and goes off after a quiet while
// (wakiepakie.ino); the wake-up show's sunrise light takes over while it runs.
void touchLight();
const unsigned long TOUCH_LIGHT_MS = 15000;

void saveSettings(); // alarm, volume, clock face, wild level, sunrise light, night start, OTA at night
void setLanguage(uint8_t lang);
bool tuneExists(int i);
int tuneCount();         // how many there are to choose from
int tuneAt(int position); // and in which order: her own songs first
int tuneNotes(int i, Step *out, int max);
void tuneName(int i, char *out, size_t size);
void chooseTune(int i);
bool playTune(const char *text); // RTTTL
bool playTuneAt(int i);
bool playSong(const Song &s, bool loop = false); // false: it has no notes

// Sounds for tap feedback.
extern const Step CLICK_SOUND[];
extern const Step MISS_SOUND[];

// ---- Screens (screens_*.cpp, show.cpp) ---------------------------------------

enum ScreenId : uint8_t
{
    SCR_CLOCK,         // E1 / E1b
    SCR_SET_ALARM,     // E2
    SCR_ALARM_CONFIRM, // E2c
    SCR_NIGHT,         // E3
    SCR_TOO_EARLY,     // E4
    SCR_SETTINGS,      // G2: her everyday settings
    SCR_VOLUME,        // G2a
    SCR_TUNE,          // G2b
    SCR_WILD,          // G2c
    SCR_CLOCK_STYLE,   // G2d
    SCR_TECH,          // T1: grown-up menu
    SCR_LANGUAGE,      // T2
    SCR_NIGHT_MODE,    // T3: the timeline and four rows
    SCR_WIFI_OFF,      // T4
    SCR_WIFI_ON,       // T6
    SCR_UPDATE,        // T7
    SCR_TESTS,         // demos and calibration (serial only now)
    SCR_LOCATION,      // T8
    SCR_CLOCK_SET,     // T9 / T9a
    SCR_RESET,         // T10
    SCR_SETUP_LANGUAGE, // O1..O7: first-time setup
    SCR_SETUP_CHARACTER, // O1b: Vem väcker?
    SCR_SETUP_WIFI,
    SCR_SETUP_LOCATION,
    SCR_SETUP_CLOCK,
    SCR_SETUP_ALARM,
    SCR_SETUP_WILD,    // O6: Hur vild?
    SCR_SETUP_DONE,
    SCR_CHARACTER,     // G2e: Vem väcker?
    SCR_NIGHT_START,   // T3b
    SCR_NIGHT_END,     // T3c
    SCR_WIFI_LIST,     // T5b: pick a network to type in on the clock
    SCR_WIFI_KEYBOARD, // T5c: its password, on an on-screen keyboard
    SCR_ADVANCED,      // System -> Avancerat: update, reset, developer mode
    SCR_DEV_TOOLS,     // developer tools, from the home screen's DEV button
    SCR_LIGHT,         // System -> Ljus: sunrise light, auto light
    SCR_THEREMIN,      // the theremin: the proximity sensor plays the buzzer
    SCR_WEATHER,       // W1: the weather, from the temperature on the Kompis clock
    SCR_WEATHER_DAYS,  // W3: the coming days
    SCR_ALARMS,        // A1: the alarms
    SCR_STOPWATCH,     // S1-S3
    SCR_TIMER,         // R1, R2
    SCR_TIMER_UP,      // R3: time's up
    SCR_AIR,           // W2: the air inside
    SCR_WEATHER_DAY,   // W4: one of the coming days
    SCR_MUSIC,         // K1: her own songs
    SCR_SONG_EDIT,     // K2
    SCR_SONG,          // K3
    SCR_SONG_NAME,     // its name, on the on-screen keyboard
    SCR_SONG_DELETE,   // K4
    SCR_SHOW,          // I1-I6, the wake-up show
};

// Tap target ids (see ui.h). One namespace for all screens.
enum TargetId : uint8_t
{
    T_NONE,
    T_ANYWHERE,
    T_BACK,
    T_GEAR,
    T_ALARM_CARD,
    T_HOUR_UP,
    T_HOUR_DOWN,
    T_MIN_UP,
    T_MIN_DOWN,
    T_ALARM_SWITCH,
    T_ALARM_DONE,
    T_TILE_VOLUME,
    T_TILE_TUNE,
    T_TILE_WILD,
    T_TILE_CLOCK,
    T_TILE_MUSIC,
    T_TILE_TECH,
    T_TILE_CHARACTER,
    T_CHAR_0, // .. + CHARACTER_COUNT - 1
    T_CHAR_LAST = T_CHAR_0 + 7,
    T_TECH_WIFI,
    T_TECH_LANGUAGE,
    T_TECH_NIGHT,
    T_TECH_LIGHT,
    T_LIGHT_SUNRISE,
    T_LIGHT_AUTO,
    T_LIGHT_WAVE,
    T_TECH_CLOCK,
    T_TECH_UPDATE,
    T_WIFI_CONNECT,
    T_NET_0,      // .. + 7: the networks in the list
    T_NET_LAST = T_NET_0 + 7,
    T_NET_RESCAN,
    T_KEY_0,      // .. + 47: the keys on the current keyboard page
    T_KEY_LAST = T_KEY_0 + 47,
    T_WIFI_CHANGE,
    T_WIFI_FORGET,
    T_UPDATE_AUTO,
    T_UPDATE_CHECK,
    T_UPDATE_INSTALL,
    T_TECH_LOCATION,
    T_TECH_RESET,
    T_TECH_ADVANCED,
    T_ADV_DEV_MODE,
    T_ADV_SHAKE,
    T_KOMPIS_AVATAR, // tapping Kompis: a short reaction
    T_ADV_DEV_TOOLS,
    T_DEV_RUN_SETUP,
    T_DEV_PHASE,
    T_DEV_START_ALARM,
    T_DEV_TESTS,
    T_DEV_WEATHER,
    T_DEV_THEREMIN,
    T_NIGHT_START_ROW,
    T_NIGHT_END_ROW,
    T_DUSK_ROW,
    T_DAWN_ROW,
    T_CITY_0, // .. + 6
    T_CITY_6 = T_CITY_0 + 6,
    T_CLOCK_AUTO,
    T_SET_UP_0, // ..+4: day, month, year, hour, minute up
    T_SET_UP_4 = T_SET_UP_0 + 4,
    T_SET_DOWN_0,
    T_SET_DOWN_4 = T_SET_DOWN_0 + 4,
    T_RESET_HOLD,
    T_RESET_CANCEL,
    T_SETUP_SKIP,
    T_SETUP_NEXT,
    T_VOLUME_0, // .. T_VOLUME_0 + 2: off, low, normal
    T_VOLUME_2 = T_VOLUME_0 + 2,
    T_VOLUME_TEST,
    T_TUNE_ROW_0, // .. + 3
    T_TUNE_ROW_3 = T_TUNE_ROW_0 + 3,
    T_TUNE_PAGE,
    T_TUNE_PLAY,
    T_WILD_0, // .. + 2
    T_WILD_2 = T_WILD_0 + 2,
    T_FACE_0, // .. + FACE_COUNT - 1
    T_FACE_LAST = T_FACE_0 + 6,
    T_LANG_SV,
    T_LANG_EN,
    T_TEST_SCREEN_DEMO,
    T_TEST_SOUND_DEMO,
    T_TEST_TOUCH,
    T_TEST_EDGE,
    T_WEATHER_CARD,   // the Kompis clock's temperature plate
    T_WEATHER_OUTSIDE, // the weather screen: the coming days
    T_WEATHER_INSIDE,  // the air inside
    T_WEATHER_AGAIN,   // no forecast: try again
    T_FORECAST_0,      // .. + 5: a coming day
    T_FORECAST_5 = T_FORECAST_0 + 5,
    T_DAY_0,          // .. + 6: an alarm's weekdays, Monday first
    T_DAY_6 = T_DAY_0 + 6,
    T_ALARM_DELETE,
    T_TAB_0,          // .. + 2: alarms, stopwatch, timer
    T_TAB_2 = T_TAB_0 + 2,
    T_ALARM_NEW,
    T_ALARM_PAGE,
    T_ALARM_ROW_0,    // .. + 2: the alarms on this page: edit
    T_ALARM_ROW_2 = T_ALARM_ROW_0 + 2,
    T_ALARM_ONOFF_0,  // .. + 2: and their switches
    T_ALARM_ONOFF_2 = T_ALARM_ONOFF_0 + 2,
    T_WATCH_LEFT,     // the stopwatch: lap / reset
    T_WATCH_GO,       // start / stop
    T_TIMER_CHOICE_0, // .. + 2
    T_TIMER_CHOICE_2 = T_TIMER_CHOICE_0 + 2,
    T_TIMER_CANCEL,
    T_TIMER_GO,       // start / pause / resume
    T_TIMER_AGAIN,
    T_TIMER_DONE,
    T_SONG_0,         // .. + 3: her songs on this page
    T_SONG_3 = T_SONG_0 + 3,
    T_SONG_NEW,
    T_SONG_PAGE,
    T_SIGN_0,         // .. + 2: plain, sharp, flat
    T_SIGN_2 = T_SIGN_0 + 2,
    T_SONG_GRID,      // where in it: tapX, tapY
    T_SONG_PART_0,    // .. + 3
    T_SONG_PART_3 = T_SONG_PART_0 + 3,
    T_SONG_PLAY,
    T_SONG_SPEED,
    T_SONG_DONE,
    T_SONG_EDIT,
    T_SONG_RENAME,
    T_SONG_WAKE,
    T_SONG_DELETE,
    T_SONG_KEEP,
    T_SONG_REMOVE,
    T_SHOW_RING,
    T_SHOW_SNOOZE,
};

extern ScreenId screen;
void goTo(ScreenId s, bool full = false); // switch screen and draw it
void drawScreen(bool full);              // redraw the current screen
extern int16_t tapX, tapY;               // where the tap that onTarget() is told about was, in px
extern bool drawsHeld;                   // drawScreen() does nothing: more is about to change
extern int timeStep;                     // what an arrow adds: 1, or 5 once it has been held for a while
void onTarget(uint8_t id);                // a tap on a target of the current screen
void screensTick();                       // time-based behaviour; called from loop()
ScreenId homeScreen();                    // the clock, or the night screen at night


// Analog dial (also drawn small on the clock-style page).
void drawDial(int16_t cx, int16_t cy, int16_t r, int hour, int minute, bool numbers);
void drawDialFace(int16_t cx, int16_t cy, int16_t r, bool numbers);
void drawDialHands(int16_t cx, int16_t cy, int16_t r, int hour, int minute);

// Where sunrise and sunset are computed for (from cityIndex, or a serial override).
extern float sunLatitude, sunLongitude;
void setCity(uint8_t index);
// Padding (design Update 24): the screens are laid out for content from 24 to
// 576 px; the drawing helpers (ui.cpp, printLeft/printCentered, drawArt,
// bigPrint, addTarget...) move it into SAFE_MARGIN..600-SAFE_MARGIN as they
// draw. Positions scale about the centre; text, icons, bitmaps and small
// shapes keep their size; big shapes (100 px or more) shrink with the layout.
// Anything at 0 or 600 (full-bleed backgrounds, the show) stays where it is.
int16_t lay(int16_t v);                  // a position
int16_t layLen(int16_t v, int16_t len);  // a length starting at position v
int16_t layR(int16_t r);                 // a radius
bool layoutOn();                         // false inside a helper that already moved its shape
// GFX shapes that move with the padding, for screens that draw them directly.
void gFillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t c);
void gFillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t c);
void gDrawPixel(int16_t x, int16_t y, uint16_t c);
void gDrawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c);
struct LayoutOff                         // draw as is, for the lifetime of this object
{
    LayoutOff();
    ~LayoutOff();
};

// Fast filled shapes (ui.cpp): same pixels as display.fillRect / fillRoundRect /
// fillScreen, written into the frame buffer a byte at a time.
void fillRectF(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void fillRoundRectF(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t color);
void fillScreenF(uint16_t color);
// A 4x4 Bayer dither (ink where the matrix value < level: 4 = 25 %, 2 = 12.5 %).
void fillDither(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t level);
uint8_t dayOfWeek(int y, int m, int d); // 0 = Sunday

// The wake-up show (show.cpp).
void showStart();
void showStop();
bool showActive();
void showTick();
void showTarget(uint8_t id);
void drawShow(bool full);

// Debug: send the frame buffer over serial (framedump.cpp).
void dumpFrame();

// ---- Demos -----------------------------------------------------------------

void runScreenDemo(); // screen_demo.cpp
void runEdgeTest();   // screen_demo.cpp
void runTouchTest();  // touch_test.cpp
void thereminConfigure(const char *preset, bool smooth); // serial: sensitivity preset, glide
void runSoundDemo();  // sound_demo.cpp
