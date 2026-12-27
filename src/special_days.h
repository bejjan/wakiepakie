// The days Kompis makes something of: birthdays, name days and notable days in Sweden, and what
// she or he says on them. To add a day or a line, edit the table in special_days.cpp.
//
// No Arduino dependencies, so it can be tested on the host (see test/). Birthdays come
// from the caller: they're kept on the clock only (greetings.cpp), never in this
// repository or the firmware, which are public.
#pragma once

#include <stdint.h>

struct Birthday
{
    char name[24]; // UTF-8
    int16_t year;  // of birth, 0 if not given (then no age is said)
    uint8_t month, day;
};
const int MAX_BIRTHDAYS = 16;
struct NameDay
{
    uint8_t month, day; // 0: none
};

enum DayMood : uint8_t
{
    MOOD_HAPPY,
    MOOD_EXCITED,
    MOOD_LAUGH,
};

enum DayHat : uint8_t
{
    HAT_NONE,
    HAT_PARTY,
    HAT_SANTA,
};

const int MAX_DAY_LINES = 8;
struct SpecialToday
{
    int lines; // 0: an ordinary day. line[0] is what's said first, a tap says the next
    char line[MAX_DAY_LINES][64];
    DayHat hat; // on a birthday always the party hat
    DayMood mood;
};

// What's special about a date. A birthday comes before a name day and that before a holiday, and
// what's today before what's tomorrow; each adds its lines. lang: 0 Swedish, 1 English. self: the
// character that says it (on their own day they say "I"), or nullptr. nameDays: of the same people,
// as many, or nullptr.
void specialDay(int year, int month, int day, uint8_t lang, const Birthday *birthdays, int count, const char *self,
                SpecialToday *out, const NameDay *nameDays = nullptr);

// "Moa 2019-05-03" or "Moa 05-03" (a name may have spaces). False if it isn't one.
bool parseBirthday(const char *text, Birthday *out);

void easterSunday(int year, int *month, int *day);
