// Host tests for alarms.cpp: which alarm rings when.
//   c++ -std=c++17 -iquote src test/alarms_test.cpp src/alarms.cpp -o /tmp/alarms_test && /tmp/alarms_test
#include "alarms.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#define CHECK(x) \
    do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

enum { MON, TUE, WED, THU, FRI, SAT, SUN };
static int at(int h, int m) { return h * 60 + m; }
static void only(Alarm a) { alarmCount = 0; alarmAdd(a); }
static bool changed;
static bool look(int day, int minute) { return alarmsLook(day, minute, &changed); }

int main()
{
    // The list stays in order of time.
    CHECK(alarmNext(MON, 0) == -1);
    CHECK(alarmAdd({9, 30, 1 << SAT | 1 << SUN, 1}) == 0);
    CHECK(alarmAdd({7, 0, WEEKDAYS, 1}) == 0);
    CHECK(alarmAdd({15, 45, 1 << TUE, 0}) == 2);
    CHECK(alarms[0].hour == 7 && alarms[1].hour == 9 && alarms[2].hour == 15);

    // The next one, over the weekend too.
    int until;
    CHECK(alarmNext(MON, at(6, 0), &until) == 0 && until == 60);
    CHECK(alarmNext(MON, at(7, 0), &until) == 0 && until == 1440); // due now: next time is tomorrow
    CHECK(alarmNext(FRI, at(8, 0), &until) == 1 && until == 1440 + 90);
    CHECK(alarmNext(SUN, at(10, 0), &until) == 0 && until == 21 * 60);

    // Rings on its days, once each, day after day.
    int rung = 0;
    CHECK(alarmsLookedAt() == -1);
    for (int d = MON; d <= SUN + 3; d++)
        for (int m = 0; m < 1440; m++)
            for (int again = 0; again < 2; again++)
                if (look(d % 7, m))
                {
                    CHECK(!again && !changed && (d % 7 <= FRI ? m == at(7, 0) : m == at(9, 30)));
                    rung++;
                }
    CHECK(rung == 10 && alarmsLookedAt() == 1439);

    // A minute the clock didn't see still counts, over midnight too; an hour is the clock being set.
    only({7, 0, 1 << MON, 1});
    CHECK(!look(MON, at(6, 59)) && look(MON, at(7, 2)) && !look(MON, at(7, 3)));
    CHECK(!look(MON, at(6, 59) - 60) && !look(MON, at(8, 0)));
    only({23, 58, 1 << SUN, 1});
    CHECK(!look(SUN, at(23, 57)) && look(MON, at(0, 1)));
    CHECK(!look(MON, at(23, 57)) && !look(TUE, at(0, 1)));
    // The time server sets it back a few seconds, over the minute: once is enough.
    only({7, 0, EVERY_DAY, 1});
    CHECK(!look(MON, at(6, 59)) && look(MON, at(7, 0)) && !look(MON, at(6, 59)) && !look(MON, at(7, 0)));
    // Set to the minute it is: next time.
    only({7, 0, EVERY_DAY, 1});
    CHECK(!look(MON, at(7, 0)));

    // Once a week: from its own minute, a week.
    only({7, 0, 1 << MON, 1});
    CHECK(alarmNext(MON, at(7, 0), &until) == 0 && until == 7 * 1440);

    // Once: at the next time, then it's off.
    only({6, 0, 0, 1});
    CHECK(alarmNext(WED, at(20, 0), &until) == 0 && until == 600);
    CHECK(!look(THU, at(5, 59)) && look(THU, at(6, 0)) && changed);
    CHECK(!alarms[0].on && !look(FRI, at(5, 59)) && !look(FRI, at(6, 0)) && !changed && alarmNext(THU, at(6, 1)) == -1);

    // The night, 19:30 - 07:30, ends at the alarm on the mornings it rings.
    const int S = at(19, 30), E = at(7, 30);
    only({6, 30, WEEKDAYS, 1});
    CHECK(alarmInNight(S, E, SUN, at(20, 0)) == at(6, 30)); // tomorrow is Monday
    CHECK(alarmInNight(S, E, MON, at(5, 0)) == at(6, 30));
    CHECK(alarmInNight(S, E, MON, at(6, 45)) == at(6, 30)); // it has rung: still over
    CHECK(alarmInNight(S, E, MON, at(9, 0)) == at(6, 30));
    CHECK(alarmInNight(S, E, FRI, at(20, 0)) == -1); // Saturday morning
    CHECK(alarmInNight(S, E, SAT, at(5, 0)) == -1);
    CHECK(alarmInNight(S, E, SAT, at(20, 0)) == -1);
    alarms[0].on = 0;
    CHECK(alarmInNight(S, E, MON, at(5, 0)) == -1);
    // One before midnight belongs to the evening's day; one outside the night doesn't count.
    only({23, 0, 1 << MON, 1});
    CHECK(alarmInNight(S, E, MON, at(20, 0)) == at(23, 0) && alarmInNight(S, E, TUE, at(1, 0)) == at(23, 0));
    CHECK(alarmInNight(S, E, TUE, at(20, 0)) == -1);
    only({8, 0, EVERY_DAY, 1});
    CHECK(alarmInNight(S, E, MON, at(5, 0)) == -1);
    // The first of two, and a night within one day (01:00 - 05:00).
    alarmAdd({6, 0, EVERY_DAY, 1}), alarmAdd({5, 0, 1 << TUE, 1});
    CHECK(alarmInNight(S, E, MON, at(2, 0)) == at(6, 0) && alarmInNight(S, E, MON, at(22, 0)) == at(5, 0));
    only({4, 0, 1 << WED, 1});
    CHECK(alarmInNight(60, 300, WED, at(3, 0)) == at(4, 0) && alarmInNight(60, 300, TUE, at(3, 0)) == -1);
    CHECK(alarmInNight(60, 300, TUE, at(20, 0)) == at(4, 0));
    only({6, 0, 0, 1}); // once, set after its time this morning: that's tomorrow's
    CHECK(alarmInNight(S, E, MON, at(6, 30)) == -1 && alarmInNight(S, E, MON, at(21, 0)) == at(6, 0));

    // Changing, removing, a full list, and saving.
    alarmCount = 0;
    for (int i = 0; i < ALARMS_MAX; i++)
        CHECK(alarmAdd({(uint8_t)(8 + i), 0, EVERY_DAY, 1}) == i);
    CHECK(alarmAdd({7, 0, 0, 1}) == -1 && alarmCount == ALARMS_MAX);
    CHECK(alarmChange(0, {23, 0, 0, 0}) == ALARMS_MAX - 1 && alarmCount == ALARMS_MAX);
    uint8_t saved[ALARMS_BYTES];
    int size = alarmsPack(saved);
    CHECK(size == ALARMS_BYTES);
    alarmCount = 0;
    CHECK(alarmsUnpack(saved, size) && alarmCount == ALARMS_MAX && alarms[8].hour == 23 && !alarms[8].on);
    while (alarmCount)
        alarmRemove(0);
    CHECK(alarmsPack(saved) == 1 && alarmsUnpack(saved, 1) && alarmCount == 0); // none is remembered too
    CHECK(!alarmsUnpack(saved, 0) && !alarmsUnpack(saved, 3));

    // The arrows: ones, and fives when held.
    CHECK(stepTime(0, true, 1, 60) == 1 && stepTime(59, true, 1, 60) == 0 && stepTime(0, false, 1, 60) == 59);
    CHECK(stepTime(7, false, 1, 24) == 6 && stepTime(99, true, 1, 100) == 0 && stepTime(0, false, 1, 100) == 99);
    CHECK(stepTime(12, true, 5, 60) == 15 && stepTime(15, true, 5, 60) == 20 && stepTime(57, true, 5, 60) == 0);
    CHECK(stepTime(12, false, 5, 60) == 10 && stepTime(10, false, 5, 60) == 5 && stepTime(0, false, 5, 60) == 55);
    CHECK(stepTime(3, false, 5, 60) == 0 && stepTime(98, true, 5, 100) == 0);

    // The days in words.
    static const char *const DAYS[] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    auto words = [](uint8_t days) {
        static char text[48];
        alarmDaysText(days, DAYS, "all", "once", text, sizeof(text));
        return std::string(text);
    };
    CHECK(words(EVERY_DAY) == "all" && words(0) == "once");
    CHECK(words(WEEKDAYS) == "Mo\u2013Fr" && words(1 << SAT | 1 << SUN) == "Sa, Su" && words(1 << WED) == "We");
    CHECK(words(1 << MON | 1 << WED | 1 << FRI) == "Mo, We, Fr");
    CHECK(words(EVERY_DAY & ~(1 << WED)) == "Mo, Tu, Th\u2013Su");
    printf("alarm tests passed\n");
}
