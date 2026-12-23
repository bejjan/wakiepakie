// Internal declarations shared by the screen files.
#pragma once

#include "alarms.h"
#include "app.h"
#include "sun.h"

// Night: from nightStartMinute (default 19:30) to nightEndMinute (default
// 07:00), ending at the alarm if that comes first.
const int DEFAULT_NIGHT_START_MINUTE = 19 * 60 + 30;
const int DEFAULT_WAKE_MINUTE = 7 * 60;

int nowMinuteOfDay();
bool alarmsCheckedNow(); // the alarms of the minute it is have been looked at: the clock may nap until the next
bool isNight(int minuteOfDay);
// Tonight's night window in minutes of the day (the alarm ends it early); false
// when start and end are the same.
bool nightWindow(int *start, int *end);
// The parts of the day (Update 31): dusk before the night and dawn after it get
// their own look on the clock (E5, E6).
enum DayPhase : uint8_t
{
    PHASE_DAY,
    PHASE_DUSK,
    PHASE_NIGHT,
    PHASE_DAWN,
};
DayPhase dayPhase(int minuteOfDay);
// The wake-up show ended: night counts as morning for a while (see dayPhase).
void wokeUp();
void forgetWokeUp();
// Night mode on every screen (design Update 13): at night, the screens she can
// open are drawn white on black (the frame is inverted in show()). Not the
// night screens themselves, the wake-up show or first-time setup.
bool invertedAtNight(ScreenId s);
bool frameIsInverted(); // the frame on the panel now
void invertFrame();     // framedump.cpp (the simulator has its own)

extern unsigned long lastInteraction; // millis() of the last tap

// Everyday (screens_everyday.cpp)
void drawClock(bool full);
void drawSetAlarm(bool full);
void drawAlarmConfirm(bool full);
void drawNight(bool full);
void drawTooEarly(bool full);
void everydayTarget(uint8_t id);
// The alarm to ring next (nullptr: none is on), and in how many minutes. As text: "07:00", or
// "Av" and false.
const Alarm *nextAlarm(int *until = nullptr);
bool nextAlarmText(char *out, size_t size);
void drawAlarmsPage(bool full); // A1
// Opens the alarms (A1); their back button, and the other two tabs', goes home.
void openAlarms();
void openTab(int tab); // 0 alarms, 1 the stopwatch, 2 the timer (timers.cpp)
void leaveTabs();
// The alarm that first-time setup sets (O5), and its arrows and switch.
Alarm &firstAlarm();
bool alarmEditTarget(uint8_t id);
// A 2 s press on the night screens shows the normal clock for 3 minutes, so a
// grown-up can still set the alarm at bedtime.
void everydayLongPress();
void nightFaceWake();
bool nightAwake(); // the night screen's sleeping face is awake: a wave (wave.h), or a tap on it

// Settings (screens_settings.cpp)
void drawSettingsMenu(bool full);
void drawVolumePage(bool full);
void drawTunePage(bool full);
void drawWildPage(bool full);
const char *wildName(uint8_t w);
void drawCharacterPage(bool full);   // G2e: Vem väcker?
const char *characterName(uint8_t ch);
void drawClockStylePage(bool full);
void drawLanguagePage(bool full);
void drawTests(bool full);
void settingsTarget(uint8_t id);

// TEKNIK (screens_tech.cpp)
void drawTechMenu(bool full);
void drawNightModePage(bool full);
void drawNightTimePage(bool full); // T3b / T3c
void drawWifiListPage(bool full);     // T5b
void drawWifiKeyboardPage(bool full); // T5c
bool keyboardTypes(uint8_t id);       // a key that leaves the others where they are
void openNameKeyboard(const char *name); // the same keyboard for a song's name, then songRenamed()
void drawNameKeyboardPage(bool full);
void nameKeyboardTap(uint8_t id);
void drawAdvancedPage(bool full);     // System -> Avancerat
void drawLightPage(bool full);        // System -> Ljus
// Kompis v2 (kompis2.cpp): the clock face, or the night screen, in eight grays with a
// black-and-white band on top that updates by itself each minute.
void kompis2Draw(bool full, bool nightScreen, bool tickled);
bool kompis2Press(uint8_t id); // shows one of its buttons pressed; false if it isn't one
bool kompis2GrayOnPanel(); // show() then makes the next screen a full refresh...
void kompis2Left();        // ...and says so
// The weather screen (weather_screen.cpp).
void openWeather(); // fetches first if what there is isn't new
void drawWeatherPage(bool full);
void drawWeatherDaysPage(bool full);
void drawAirPage(bool full);
void drawWeatherDayPage(bool full);
void weatherTarget(uint8_t id);
void weatherScreenTick(); // from screensTick, twice a second: redraws when something new has arrived
// "Gör musik" (music_screen.cpp): her own songs.
void songsLoad();
void songName(const Song &s, char *out, size_t size); // "Min låt 1" until it gets a name
bool songNameFits(const char *name);
void songRenamed(const char *name);
void drawSongsPage(bool full);
void drawSongEditor(bool full);
void drawSongPage(bool full);
void drawDeleteSongPage(bool full);
void musicTarget(uint8_t id);
bool editorTakes(uint8_t id); // the grid and the signs: many quick taps
void musicTick();             // from screensTick: the marker follows the melody; saves
void drawThereminPage(bool full);     // theremin.cpp
void openTheremin(ScreenId from);     // the theremin screen; back goes to `from`
ScreenId thereminParent();
void thereminTick();                  // from screensTick: redraws, and stops when the screen is left
void drawDevToolsPage(bool full);     // developer tools
void drawWifiOffPage(bool full);
void drawWifiOnPage(bool full);
void drawUpdatePage(bool full);
void drawLocationPage(bool full);
void drawClockSetPage(bool full);
void drawResetPage(bool full);
void techTarget(uint8_t id);
bool isTechScreen(ScreenId s);
void techTick(); // follows Wi-Fi state changes on the Wi-Fi pages
// Pieces first-time setup shares with TEKNIK.
void openWifiListFromSetup();         // T5b/T5c, returning to O3 (connected) or O2
void clockEditBegin();                // the T9 columns start from the RTC
bool clockEditTarget(uint8_t id);     // a column's up/down; false if not one
void clockEditSave();                 // writes the RTC
void clockEditValues(char value[5][8]);
void formatLastSync(char *out, size_t size); // "i dag 03:00"

// First-time setup, O1-O7 (screens_setup.cpp)
struct PxSteps;
void drawCharacterCards(PxSteps steps); // on the canvas: the settings page, and setup's step
void drawWildCards(PxSteps steps, bool chosen = true); // chosen: the current one is marked
bool isSetupScreen(ScreenId s);
void setupRehearse(); // the developer tools' replay: show every step, Wi-Fi too
bool setupRehearsing();
void setupRehearsalOver(); // an alarm went off meanwhile
void drawSetupPage(bool full);
void setupTarget(uint8_t id);
void setupTick();
void setupSteps(int step, int *at, int *count); // of the steps this run shows (O2 = step 2), which one it is, from 0

// Today's sunrise and sunset at the chosen place (clock_faces.cpp, cached per day).
SunTimes todaysSun();

// Clock faces (clock_faces.cpp).
const char *clockFaceName(uint8_t face);
void drawClockFace(uint8_t face, int hour, int minute);         // full size, on the idle clock
void drawClockFacePreview(uint8_t face, int16_t x, int16_t y); // in a 264x140 picker card

// Back button and outlined title, as on every settings page.
// font: PixelTitle unless given (setup shrinks a title that would reach its dots).
void titleBar(const char *title, const GFXfont *font = nullptr, bool close = false);
