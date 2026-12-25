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
// Whether a screen has its night colours now: at night, those she can open. Never the wake-up show
// or first-time setup.
bool nightColours(ScreenId s);

extern unsigned long lastInteraction; // millis() of the last tap

// Everyday (screens_everyday.cpp)
void drawClock(bool full);
void drawSetAlarm(bool full);
void drawAlarmDays(bool full);
void drawPickDays(bool full);
void drawAlarmConfirm(bool full);
void drawNight(bool full);
void drawTooEarly(bool full);
void everydayTarget(uint8_t id);
// The alarm to ring next (nullptr: none is on), and in how many minutes. As text: "07:00", or
// "Av" and false.
const Alarm *nextAlarm(int *until = nullptr);
bool nextAlarmText(char *out, size_t size);
void drawAlarmsPage(bool full); // A1
// Opens the alarms (A1), or the timer beside them; the back button of all three goes where they were
// opened: the app page or home.
void openAlarms();
void rememberWayBack(); // the screen that's about to open goes back to this one, if it's the app page
ScreenId wayBack();
void openTab(int tab); // 0 alarms, 1 the stopwatch, 2 the timer (timers.cpp)
void leaveTabs();
// The alarm that first-time setup sets (O5), and its arrows and switch.
Alarm &firstAlarm();
bool alarmEditTarget(uint8_t id);
// A 2 s press on the night screens shows the normal clock for 3 minutes, so a
// grown-up can still set the alarm at bedtime.
void everydayLongPress();
void nightFaceWake();
bool nightAwake(); // the night screen's sleeping face is awake: a hand, being moved, or a tap on it

// Settings (screens_settings.cpp)
void drawSettingsMenu(bool full);
void drawVolumePage(bool full);
void drawTunePage(bool full);
void drawWildPage(bool full);
const char *wildName(uint8_t w);
void drawCharacterPage(bool full);   // G2e: Vem väcker?
void drawAlarmSettings(bool full);   // M3: Alarmet
const char *characterName(uint8_t ch);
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
void kompis2Left();        // another screen is on the panel now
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
void drawSongSettings(bool full);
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
// On the canvas: the settings pages, and setup's steps. chosen: the current one is marked.
void drawCharacterCards(PxSteps steps, bool chosen = true);
void drawWildCards(PxSteps steps, bool chosen = true);
bool isSetupScreen(ScreenId s);
void setupRehearse(); // the developer tools' replay: show every step, Wi-Fi too
bool setupRehearsing();
void setupRehearsalOver(); // an alarm went off meanwhile
void drawSetupPage(bool full);
void setupTarget(uint8_t id);
void setupUnwrap(); // the bell on the gift page has been dragged across
void setupTick();
void setupSteps(int step, int *at, int *count); // of the steps this run shows (O2 = step 2), which one it is, from 0
