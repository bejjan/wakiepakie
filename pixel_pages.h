// The redesigned screens' layouts (design Updates 52 and 53), on the pixel canvas (pixel.h).
// They only draw what they're given: what to show, and what a tap does, is up to the screen files.
#pragma once

#include "pixel.h"
#include "special_days.h"
#include "sprites.h"
#include "weather.h"

PxIcon weatherIcon(WeatherCond c, bool night); // (weather_screen.cpp)

struct PxHour
{
    char label[8]; // "NU", "22"
    PxIcon icon;
    char value[8]; // "-3°"
};
struct PxReading
{
    PxIcon icon;
    char value[12];
    const char *label;
};
struct WeatherPage // W1, W1n; W1o without data
{
    const char *city;
    bool data;
    PxIcon messageIcon; // without data: why
    const char *message[2];
    char temperature[8];
    char lines[3][32]; // the weather, feels like, wind
    PxHour hours[4];
    PxReading inside[4];
    bool insideOpens; // "Inne" is a button
};
void pageWeather(const WeatherPage &p);

struct PxDay
{
    char name[12];
    PxIcon icon;
    char chance[8], low[8], high[8];
};
void pageDays(const PxDay *days, int count); // W3, W3n: up to six

struct SettingsPage // G2, G2n
{
    bool volumeOn, shakeOn; // off: an outlined pill
    const char *character, *volume, *wild, *shake;
    char tune[40]; // shortened if it's too long
};
void pageSettings(const SettingsPage &p);

struct AlarmRow
{
    char time[8];
    uint8_t days; // bit 0 Monday .. bit 6 Sunday; 0: once
    bool on;
};
// A1, A1n, A1e: up to three. page: "1/2", or nullptr. canAdd: there's room for another.
void pageAlarms(const AlarmRow *rows, int count, const char *page, bool canAdd);

struct LapRow
{
    int number;
    char time[12];
};
// S1 - S3. laps: up to four, the newest first.
void pageStopwatch(int minutes, int seconds, bool running, bool zero, const LapRow *laps, int count);

const int TIMER_CHOICES = 3;
const uint8_t TIMER_CHOICE[TIMER_CHOICES] = {2, 5, 10}; // minutes
void pageTimerSet(int minutes, int seconds);                                           // R1
void pageTimerRun(int minutes, int seconds, bool paused, float left);                  // R2; left: 1 .. 0
void pageTimerUp(uint8_t character);                                                   // R3

// A2, A2b. days: bit 0 Monday .. bit 6 Sunday.
void pageEditAlarm(int hour, int minute, uint8_t days, bool isNew);

// A special day on the clock face (H11 - H15): the head to the right, saying something to the
// left. Only on the cells x 8 - 190, y 77 - 151, in pure black and white.
void pageSpecial(uint8_t character, DayMood mood, DayHat hat, const char *text);

// The clock face's three buttons (H1 - H10), on the cells x 10 - 189, y 151 - 189.
void pageHomeButtons(PxIcon weather, const char *temperature, const char *alarm, bool alarmOn);
// Above them: the date and the time, and the character, whose hair covers a little of the digits.
const int HOME_DATE_MAX = 106; // cells; a wider date reaches the battery
void pageHomeClock(const char *date, const char *time);
void pageHomeHead(uint8_t character, ExpressionId expr);
