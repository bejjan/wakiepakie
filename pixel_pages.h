// The redesigned screens' layouts (design Updates 52 and 53), on the pixel canvas (pixel.h).
// They only draw what they're given: what to show, and what a tap does, is up to the screen files.
#pragma once

#include "pixel.h"
#include "special_days.h"
#include "characters.h"
#include "weather.h"

PxIcon weatherIcon(WeatherCond c, bool night); // (weather_screen.cpp)

struct PxReading // in "Ute" and "Inne"
{
    const char *label; // "22", "TEMP"
    PxIcon icon;
    char value[12]; // "-3°"
};
struct PxBlock
{
    int count; // of cells; 0: nothing to show yet, and this instead
    PxReading cells[3];
    PxIcon emptyIcon;
    const char *empty;
};
struct WeatherPage // W1; W1o without data
{
    const char *city;
    bool data;
    PxIcon messageIcon; // without data: why
    const char *message[2];
    char temperature[8];
    const char *words; // "Snöar, känns kallare"
    int clothes;
    struct
    {
        PxWear what;
        const char *name; // in capitals
    } wear[4];
    PxBlock outside, inside;
};
void pageWeather(const WeatherPage &p);

struct PxDay
{
    char name[12];
    PxIcon icon;
    char chance[8], low[8], high[8];
};
void pageDays(const PxDay *days, int count); // W3, W3n: up to six, each a button (T_FORECAST_0 ..)

struct DayPage // W4: one day
{
    const char *title, *date;
    char temperature[8];   // the highest
    char lines[3][32];     // the weather, the lowest, the wind
    struct
    {
        PxIcon icon;
        char temperature[8], chance[8];
    } parts[4];            // night, morning, day, evening
    int over;              // so many of them have passed
    PxReading facts[4];
};
void pageDay(const DayPage &p);

enum PxHead : uint8_t
{
    HEAD_MOA_THINKING,
    HEAD_MOA_SURPRISED,
    HEAD_DAD_THINKING,
};
// W3w, W3o, W3f: no forecast to show, and why.
void pageNoDays(PxHead head, const char *word, const char *const lines[2], bool again);
// W2l, W2e: the air inside, while there's no telling how good it is.
void pageAir(PxHead head, const char *word, const char *const lines[2], const PxReading values[3]);
// W2t, W2f, W2p, W2x: over that page, what a value is and means. which: 0 - 2, as in values. number:
// where on the scale; NAN when there's nothing to show.
void popupAir(int which, const char *value, float number);

void alarmDaysLine(uint8_t days, char *out, int size); // which days, in words, at most 108 wide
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
void pageAlarmDays(uint8_t days); // all of them, or some
void pagePickDays(uint8_t days);  // a switch for each

// A special day on the clock face (H11 - H15): the head to the right, saying something to the
// left. Only on the cells x 8 - 190, y 77 to the buttons, in pure black and white.
void pageSpecial(uint8_t character, DayMood mood, DayHat hat, const char *text);

// The clock face's three buttons (H1 - H10), on the cells x 10 - 189, y HOME_BUTTONS_Y - 189. What stands on
// them (the head, the speech bubble) is drawn for HEADS_STAND_ON, and goes down with them.
const int HOME_BUTTONS_Y = 154, HOME_BUTTONS_END = 190, HEADS_STAND_ON = 151;
void pageHomeButtons(PxIcon weather, const char *temperature, const char *alarm, bool alarmOn);
// Above them: the date and the time, and the character, whose hair covers a little of the digits.
const int HOME_DATE_MAX = 106; // cells; a wider date reaches the battery
void pageHomeClock(const char *date, const char *time);
void pageHomeHead(uint8_t character, ExpressionId expr);
