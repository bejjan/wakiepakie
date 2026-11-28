// Internal declarations shared by the screen files.
#pragma once

#include "app.h"

// Night: from nightStartMinute (a setting, default 19:30) until wake-up (the
// alarm time, or 07:00 with the alarm off).
const int DEFAULT_NIGHT_START_MINUTE = 19 * 60 + 30;
const int DEFAULT_WAKE_MINUTE = 7 * 60;

int nowMinuteOfDay();
int wakeMinuteOfDay();
bool isNight(int minuteOfDay);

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
// KLAR! button (E2, T3).
void drawDoneButton(uint8_t id);
// A 2 s press on the night screens shows the normal clock for 3 minutes, so a
// grown-up can still set the alarm at bedtime.
void everydayLongPress();

// Settings (screens_settings.cpp)
void drawSettingsMenu(bool full);
void drawVolumePage(bool full);
void drawTunePage(bool full);
void drawWildPage(bool full);
void drawClockStylePage(bool full);
void drawLanguagePage(bool full);
void drawTests(bool full);
void settingsTarget(uint8_t id);

// TEKNIK (screens_tech.cpp)
void drawTechMenu(bool full);
void drawNightModePage(bool full);
void drawWifiOffPage(bool full);
void drawWifiSetupPage(bool full);
void drawWifiOnPage(bool full);
void drawUpdatePage(bool full);
void techTarget(uint8_t id);
bool isTechScreen(ScreenId s);
void techTick(); // follows Wi-Fi state changes on the Wi-Fi pages

// Clock faces (clock_faces.cpp).
const char *clockFaceName(uint8_t face);
void drawClockFace(uint8_t face, int hour, int minute);         // full size, on the idle clock
void drawClockFacePreview(uint8_t face, int16_t x, int16_t y); // in a 264x140 picker card

// Back button and outlined title, as on every settings page.
void titleBar(const char *title);
