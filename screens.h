// Internal declarations shared by the screen files.
#pragma once

#include "app.h"
#include "sun.h"

// Night: from nightStartMinute (default 19:30) to nightEndMinute (default
// 07:00), ending at the alarm if that comes first.
const int DEFAULT_NIGHT_START_MINUTE = 19 * 60 + 30;
const int DEFAULT_WAKE_MINUTE = 7 * 60;

int nowMinuteOfDay();
bool alarmsCheckedNow(); // the alarm has been looked at for the minute it is: the clock may nap until the next
int wakeMinuteOfDay();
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
// Opens the set-alarm screen (E2); its back button returns to returnTo.
void openSetAlarm(ScreenId returnTo);
// The E2-style number card with up/down bars (also used for the night start).
void drawNumberCard(int16_t x, int16_t y, int16_t h, int value);
// KLAR! button (E2, T3), or another label (NÄSTA in first-time setup).
void drawDoneButton(uint8_t id, Str label = S_ALARM_DONE_BUTTON);
// E2's hour and minute cards and PÅ/AV switch (also O5), and their taps.
void drawAlarmEditor();
bool alarmEditTarget(uint8_t id);
// A 2 s press on the night screens shows the normal clock for 3 minutes, so a
// grown-up can still set the alarm at bedtime.
void everydayLongPress();

// Settings (screens_settings.cpp)
void drawSettingsMenu(bool full);
void drawVolumePage(bool full);
void drawTunePage(bool full);
void drawWildPage(bool full);
void drawWildCards(bool showChoice); // the question and the three cards (G2c, O6)
void drawCharacterPage(bool full);   // G2e: Vem väcker?
void drawCharacterCards(bool showChoice); // its question and cards (G2e, O1b)
const char *characterName(uint8_t ch);
void drawClockStylePage(bool full);
void drawLanguagePage(bool full);
void drawLanguageCards(); // the Svenska / English cards (T2)
void drawTests(bool full);
void settingsTarget(uint8_t id);

// TEKNIK (screens_tech.cpp)
void drawTechMenu(bool full);
void drawNightModePage(bool full);
void drawNightTimePage(bool full); // T3b / T3c
void drawWifiListPage(bool full);     // T5b
void drawWifiKeyboardPage(bool full); // T5c
void drawAdvancedPage(bool full);     // System -> Avancerat
void drawLightPage(bool full);        // System -> Ljus
// Kompis v2 (kompis2.cpp): the clock face, or the night screen, in eight grays with a
// black-and-white band on top that updates by itself each minute.
void kompis2Draw(bool full, bool nightScreen, bool tickled);
bool kompis2GrayOnPanel(); // show() then makes the next screen a full refresh...
void kompis2Left();        // ...and says so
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
void drawWifiOffBody();               // T4's status panel and "pick a network" button
void openWifiListFromSetup();         // T5b/T5c, returning to O3 (connected) or O2
void drawCityRows(int16_t y0, int16_t pitch, int16_t h); // T8's city list
void clockEditBegin();                // the T9 columns start from the RTC
bool clockEditTarget(uint8_t id);     // a column's up/down; false if not one
void clockEditSave();                 // writes the RTC
void drawClockColumns(int16_t labelY, int16_t colY, int16_t colH);
void formatLastSync(char *out, size_t size); // "i dag 03:00"
void outlinedButton(int16_t x, int16_t y, int16_t w, int16_t h, void (*icon)(int16_t, int16_t, int16_t, uint16_t),
                    const char *label, uint8_t id);

// First-time setup, O1-O7 (screens_setup.cpp)
bool isSetupScreen(ScreenId s);
void setupRehearse(); // the developer tools' replay: show every step, Wi-Fi too
void drawSetupPage(bool full);
void setupTarget(uint8_t id);
void setupTick();
void setupProgressDots(int step); // the dots at the top right (O2 = step 2), for T5b/T5c in setup

// Today's sunrise and sunset at the chosen place (clock_faces.cpp, cached per day).
SunTimes todaysSun();

// Clock faces (clock_faces.cpp).
const char *clockFaceName(uint8_t face);
void drawClockFace(uint8_t face, int hour, int minute);         // full size, on the idle clock
void drawClockFacePreview(uint8_t face, int16_t x, int16_t y); // in a 264x140 picker card

// Back button and outlined title, as on every settings page.
// font: PixelTitle unless given (setup shrinks a title that would reach its dots).
void titleBar(const char *title, const GFXfont *font = nullptr, bool close = false);
