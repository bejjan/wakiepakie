// The alarms: up to nine, each with its weekdays (design Update 52, A1 and A2). Only the list
// and the arithmetic, no hardware: tested by test/alarms_test.cpp. Saved by saveSettings(),
// rung by screensTick().
#pragma once

#include <stdint.h>

struct Alarm
{
    uint8_t hour, minute;
    uint8_t days; // bit 0 Monday .. bit 6 Sunday; 0: once, at its next time, then it's off
    uint8_t on;
};

const int ALARMS_MAX = 9;
const uint8_t EVERY_DAY = 0x7F, WEEKDAYS = 0x1F;
extern Alarm alarms[ALARMS_MAX]; // by time of day
extern int alarmCount;

// Weekdays here: 0 Monday .. 6 Sunday.
int alarmAdd(const Alarm &a); // where it ended up; -1: the list is full
void alarmRemove(int i);
// An arrow at an hour, a minute or a second, which goes round at count. Steps of more than one
// stop at the multiples: 12, 15, 20.
int stepTime(int value, bool up, int step, int count);
int alarmChange(int i, const Alarm &a); // where it ended up
// Minutes from now until it rings: 1 .. a week (what's due this very minute is next time's).
// -1: it's off.
int alarmUntil(const Alarm &a, int weekday, int minuteOfDay);
int alarmNext(int weekday, int minuteOfDay, int *until = nullptr); // the first to ring; -1: none
// Is it time to ring? Asked often; looks at every minute since the last time, once each, so one
// that the clock was too busy to see isn't lost. The ones that ring once are off then (*changed).
// Not for one set to the minute it already is, nor after the clock was set to another time.
bool alarmsLook(int weekday, int minuteOfDay, bool *changed);
int alarmsLookedAt(); // the latest minute, or -1
// The night from start to end (minutes of the day) that's on, or nearest: the time of the first
// alarm that rings in it, which ends it, or -1.
int alarmInNight(int start, int end, int weekday, int minuteOfDay);

// The days in words: "Mån–fre", "Mån, ons, fre". names: seven short ones, Monday first; every: for all
// of them; once: for none.
void alarmDaysText(uint8_t days, const char *const *names, const char *every, const char *once, char *out, int size);

// For saving: a version byte, then the alarms. load: false if it isn't one of these.
const int ALARMS_BYTES = 1 + ALARMS_MAX * 4;
int alarmsPack(uint8_t *out); // how many bytes
bool alarmsUnpack(const uint8_t *in, int size);
