// Host test for the special days:
//   c++ -std=c++17 -iquote src test/special_days_test.cpp src/special_days.cpp src/text.cpp -o build/special_days_test && build/special_days_test
// Add a year ("... 2027") to print that year's calendar. The people here are made up.
#include "special_days.h"
#include <assert.h>
#include <initializer_list>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Birthday PEOPLE[] = {{"Alva", 2019, 5, 3}, {"Åke", 0, 12, 24}, {"Skott", 2016, 2, 29}, {"Bo", 1980, 5, 3}};

static SpecialToday on(int y, int m, int d, int people = 0, const char *self = nullptr, int lang = 0)
{
    SpecialToday t;
    specialDay(y, m, d, lang, PEOPLE, people, self, &t);
    return t;
}
static void first(int y, int m, int d, const char *want)
{
    SpecialToday t = on(y, m, d);
    const char *got = t.lines ? t.line[0] : "";
    if (strcmp(got, want))
        printf("%d-%02d-%02d: \"%s\", want \"%s\"\n", y, m, d, got, want), exit(1);
}
static bool says(const SpecialToday &t, const char *text)
{
    for (int i = 0; i < t.lines; i++)
        if (!strcmp(t.line[i], text))
            return true;
    return false;
}

int main(int argc, char **argv)
{
    if (argc > 1)
    {
        int y = atoi(argv[1]);
        for (int m = 1; m <= 12; m++)
            for (int d = 1; d <= 31; d++)
            {
                if (d > (m == 2 ? 28 : m == 4 || m == 6 || m == 9 || m == 11 ? 30 : 31))
                    continue;
                SpecialToday t = on(y, m, d);
                for (int i = 0; i < t.lines; i++)
                    i ? printf(" / %s", t.line[i]) : printf("%d-%02d-%02d  %s", y, m, d, t.line[i]);
                if (t.lines)
                    puts("");
            }
        return 0;
    }
    // Easter, from published tables.
    static const int EASTER[][3] = {{2024, 3, 31}, {2025, 4, 20}, {2026, 4, 5}, {2027, 3, 28}, {2028, 4, 16}, {2030, 4, 21}, {2038, 4, 25}};
    for (auto &e : EASTER)
    {
        int m, d;
        easterSunday(e[0], &m, &d);
        assert(m == e[1] && d == e[2]);
    }
    // The moving days, from Swedish calendars.
    first(2026, 2, 17, "Fettisdagen! Semla!");
    first(2027, 2, 9, "Fettisdagen! Semla!");
    first(2026, 4, 4, "Glad påsk!");
    first(2026, 5, 31, "Grattis alla mammor!");
    first(2027, 5, 30, "Grattis alla mammor!");
    first(2026, 6, 19, "Glad midsommar!");
    first(2027, 6, 25, "Glad midsommar!");
    first(2026, 11, 8, "Grattis alla pappor!");
    first(2027, 11, 14, "Grattis alla pappor!");
    first(2026, 11, 29, "Första advent!");
    first(2027, 11, 28, "Första advent!");
    first(2028, 12, 3, "Första advent!");
    first(2026, 12, 20, "Fjärde advent!");
    first(2027, 4, 10, "Bulle med bulle-dagen!");
    first(2027, 11, 7, "Kladdkakans dag!");
    // Two on one day: the bigger one first, the other still said.
    first(2026, 12, 13, "Glad Lucia!");
    assert(says(on(2026, 12, 13), "Tredje advent!"));
    first(2028, 12, 24, "Ho ho ho! God jul!");
    assert(says(on(2028, 12, 24), "Fjärde advent!"));
    first(2027, 3, 25, "Glad påsk, alla häxor!");
    assert(says(on(2027, 3, 25), "Våffeldagen!"));
    // The day before, over a year's end too; an ordinary day says nothing.
    first(2026, 12, 23, "I morgon är det julafton!");
    assert(on(2026, 12, 23).hat == HAT_NONE);
    first(2026, 12, 22, "");
    first(2026, 7, 14, "");
    assert(on(2026, 12, 31).hat == HAT_PARTY && on(2027, 1, 1).hat == HAT_PARTY);
    assert(on(2026, 12, 24).hat == HAT_SANTA && on(2026, 12, 25).hat == HAT_SANTA && on(2026, 12, 26).hat == HAT_NONE);

    // Birthdays: both people congratulated first, then ages, a hat, and the day before.
    SpecialToday t = on(2027, 5, 3, 4);
    assert(t.hat == HAT_PARTY && !strcmp(t.line[0], "Grattis Alva!") && !strcmp(t.line[1], "Grattis Bo!"));
    assert(says(t, "Alva fyller 8 år!") && says(t, "Bo fyller 47 år!"));
    assert(says(on(2027, 5, 2, 4), "I morgon fyller Alva år!") && on(2027, 5, 2, 4).hat == HAT_NONE);
    // The character's own, in either case; and in English.
    assert(!strcmp(on(2027, 5, 3, 1, "ALVA").line[0], "Jag fyller år i dag!"));
    assert(!strcmp(on(2027, 5, 3, 1, nullptr, 1).line[0], "Happy birthday Alva!"));
    // Before Christmas, which is still said; no year, so no age.
    t = on(2026, 12, 24, 4);
    assert(!strcmp(t.line[0], "Grattis Åke!") && says(t, "Ho ho ho! God jul!") && t.hat == HAT_PARTY && t.mood == MOOD_EXCITED);
    for (int i = 0; i < t.lines; i++)
        assert(!strstr(t.line[i], "Åke fyller"));
    // A name that starts with a small letter gets a capital at the start of a sentence only.
    Birthday granny[] = {{"farmor Åsa", 1950, 7, 1}};
    specialDay(2027, 7, 1, 0, granny, 1, nullptr, &t);
    assert(!strcmp(t.line[0], "Grattis farmor Åsa!") && !strcmp(t.line[1], "Farmor Åsa fyller 77 år!"));
    // Name days: after a birthday, before a holiday, and no hat.
    static const NameDay NAMES[] = {{5, 3}, {4, 10}, {0, 0}, {7, 14}};
    specialDay(2027, 5, 3, 0, PEOPLE, 4, nullptr, &t, NAMES);
    assert(!strcmp(t.line[0], "Grattis Alva!") && says(t, "Alva har namnsdag!") && t.hat == HAT_PARTY);
    specialDay(2027, 4, 10, 0, PEOPLE, 4, nullptr, &t, NAMES);
    assert(!strcmp(t.line[0], "Åke har namnsdag!") && !strcmp(t.line[1], "Grattis Åke!"));
    assert(says(t, "Bulle med bulle-dagen!") && t.hat == HAT_NONE);
    specialDay(2027, 7, 14, 0, PEOPLE, 4, "bo", &t, NAMES);
    assert(t.lines == 1 && !strcmp(t.line[0], "Jag har namnsdag i dag!"));
    specialDay(2027, 7, 14, 1, PEOPLE, 4, nullptr, &t, NAMES);
    assert(!strcmp(t.line[0], "It's Bo's name day!") && !strcmp(t.line[1], "Happy name day Bo!"));
    specialDay(2027, 7, 1, 0, granny, 1, nullptr, &t, (const NameDay[]){{7, 1}});
    assert(says(t, "Farmor Åsa har namnsdag!") && says(t, "Grattis farmor Åsa!"));
    // 29 February.
    assert(on(2027, 2, 28, 4).hat == HAT_PARTY && on(2028, 2, 28, 4).hat == HAT_NONE && on(2028, 2, 29, 4).hat == HAT_PARTY);
    assert(says(on(2028, 2, 28, 4), "I morgon fyller Skott år!"));

    // Typed in.
    Birthday b;
    assert(parseBirthday("Alva 2019-05-03", &b) && !strcmp(b.name, "Alva") && b.year == 2019 && b.month == 5 && b.day == 3);
    assert(parseBirthday("  Farmor Åsa  12-24", &b) && !strcmp(b.name, "Farmor Åsa") && !b.year && b.month == 12);
    for (const char *bad : {"", "Alva", "2019-05-03", "Alva 2019-13-03", "Alva 02-30", "Alva 2019-02-29", "Alva 5/3",
                            "A;b 05-03", "Alva 05-03x", "Someone with far too long a name 05-03"})
        assert(!parseBirthday(bad, &b));
    puts("special day tests passed");
}
