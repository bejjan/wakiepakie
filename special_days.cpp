#include "special_days.h"
#include "text.h"
#include "scan.h"

#include <stdio.h>
#include <string.h>

namespace
{
// ---- Dates ------------------------------------------------------------------------------

// Days since 1970-01-01, and back.
long dayNumber(int y, int m, int d)
{
    y -= m <= 2;
    long era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

void fromDayNumber(long n, int *y, int *m, int *d)
{
    n += 719468;
    long era = n / 146097, doe = n - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp < 10 ? mp + 3 : mp - 9;
    *y = yoe + era * 400 + (*m <= 2);
}

int weekday(long n) { return (n + 4) % 7; } // 0 = Sunday

bool leapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

// The first such weekday on or after a date.
long onOrAfter(int y, int m, int d, int wanted)
{
    long n = dayNumber(y, m, d);
    return n + (wanted - weekday(n) + 7) % 7;
}

// ---- The days ----------------------------------------------------------------------------

enum Rule : uint8_t
{
    FIXED,       // a = month, b = day
    EASTER,      // a = days from Easter Sunday
    ON_OR_AFTER, // the first weekday c on or after month a, day b
};
enum Weekdays : uint8_t
{
    SUN = 0,
    FRI = 5,
};

struct Day
{
    Rule rule;
    int8_t a, b, c;
    DayHat hat;
    DayMood mood;
    // Swedish and English: what's said first, on a tap, and the day before (or nullptr).
    const char *say[2], *more[2], *before[2];
};

// When two fall on the same day, the one first in this table is said first.
const Day DAYS[] = {
    // Christmas and New Year
    {FIXED, 12, 24, 0, HAT_SANTA, MOOD_LAUGH, {"Ho ho ho! God jul!", "Ho ho ho! Merry Christmas!"},
     {"Finns det några snälla barn?", "Any good children here?"}, {"I morgon är det julafton!", "Tomorrow is Christmas Eve!"}},
    {FIXED, 12, 25, 0, HAT_SANTA, MOOD_HAPPY, {"God jul!", "Merry Christmas!"}, {"Mys i pyjamas!", "Pyjama day!"}, {}},
    {FIXED, 12, 26, 0, HAT_NONE, MOOD_HAPPY, {"God fortsättning!", "Happy holidays!"}, {}, {}},
    {FIXED, 12, 31, 0, HAT_PARTY, MOOD_EXCITED, {"Gott nytt år!", "Happy New Year!"},
     {"Snart smäller det!", "Fireworks soon!"}, {"I morgon är det nyårsafton!", "Tomorrow is New Year's Eve!"}},
    {FIXED, 1, 1, 0, HAT_PARTY, MOOD_HAPPY, {"Gott nytt år!", "Happy New Year!"}, {"Ett helt nytt år!", "A brand new year!"}, {}},
    {FIXED, 1, 13, 0, HAT_NONE, MOOD_HAPPY, {"Tjugondag Knut!", "Knut's day!"},
     {"Nu dansas granen ut!", "Out goes the tree!"}, {}},
    {FIXED, 12, 13, 0, HAT_NONE, MOOD_HAPPY, {"Glad Lucia!", "Happy Lucia!"},
     {"Lussekatt till mig?", "A saffron bun for me?"}, {"I morgon är det Lucia!", "Tomorrow is Lucia!"}},
    // Easter
    {EASTER, -47, 0, 0, HAT_NONE, MOOD_EXCITED, {"Fettisdagen! Semla!", "Semla day!"},
     {"Mums! En till!", "Yum! One more!"}, {}},
    {EASTER, -3, 0, 0, HAT_NONE, MOOD_HAPPY, {"Glad påsk, alla häxor!", "Happy Easter, witches!"}, {}, {}},
    {EASTER, -1, 0, 0, HAT_NONE, MOOD_EXCITED, {"Glad påsk!", "Happy Easter!"},
     {"Var är mitt ägg?", "Where's my egg?"}, {"I morgon är det påskafton!", "Tomorrow is Easter Eve!"}},
    {EASTER, 0, 0, 0, HAT_NONE, MOOD_HAPPY, {"Glad påsk!", "Happy Easter!"}, {"Finns det godis kvar?", "Any sweets left?"}, {}},
    // The rest of the year
    {FIXED, 2, 14, 0, HAT_NONE, MOOD_HAPPY, {"Glad alla hjärtans dag!", "Happy Valentine's Day!"},
     {"Du är bäst!", "You're the best!"}, {}},
    {FIXED, 3, 25, 0, HAT_NONE, MOOD_EXCITED, {"Våffeldagen!", "Waffle day!"}, {"Med sylt och grädde!", "With jam and cream!"}, {}},
    {FIXED, 4, 1, 0, HAT_NONE, MOOD_LAUGH, {"April, april!", "April Fools!"}, {"Jag lurade dig!", "Got you!"}, {}},
    {FIXED, 4, 10, 0, HAT_NONE, MOOD_EXCITED, {"Bulle med bulle-dagen!", "Bun in a bun day!"},
     {"En chokladboll i en fralla!", "A chocolate ball in a roll!"}, {}},
    {FIXED, 4, 30, 0, HAT_NONE, MOOD_HAPPY, {"Glad Valborg!", "Happy Walpurgis!"}, {"Nu är det vår!", "It's spring!"}, {}},
    {ON_OR_AFTER, 5, 25, SUN, HAT_NONE, MOOD_HAPPY, {"Grattis alla mammor!", "Happy Mother's Day!"},
     {"Krama mamma!", "Hug your mum!"}, {"I morgon är det mors dag!", "Mother's Day tomorrow!"}},
    {FIXED, 6, 6, 0, HAT_NONE, MOOD_HAPPY, {"Hurra för Sverige!", "Hooray for Sweden!"}, {}, {}},
    {ON_OR_AFTER, 6, 19, FRI, HAT_NONE, MOOD_EXCITED, {"Glad midsommar!", "Happy Midsummer!"},
     {"Små grodorna!", "Let's dance!"}, {"I morgon är det midsommar!", "Midsummer tomorrow!"}},
    {FIXED, 10, 4, 0, HAT_NONE, MOOD_EXCITED, {"Kanelbullens dag!", "Cinnamon bun day!"}, {"Mums!", "Yum!"}, {}},
    {FIXED, 10, 31, 0, HAT_NONE, MOOD_LAUGH, {"Bu! Glad Halloween!", "Boo! Happy Halloween!"},
     {"Bus eller godis?", "Trick or treat?"}, {}},
    {FIXED, 11, 7, 0, HAT_NONE, MOOD_EXCITED, {"Kladdkakans dag!", "Sticky cake day!"},
     {"Kladdigast vinner!", "The stickiest wins!"}, {}},
    {ON_OR_AFTER, 11, 8, SUN, HAT_NONE, MOOD_HAPPY, {"Grattis alla pappor!", "Happy Father's Day!"},
     {"Krama pappa!", "Hug your dad!"}, {"I morgon är det fars dag!", "Father's Day tomorrow!"}},
    {ON_OR_AFTER, 11, 27, SUN, HAT_NONE, MOOD_HAPPY, {"Första advent!", "First Advent!"}, {"Tänd ett ljus!", "Light one candle!"}, {}},
    {ON_OR_AFTER, 12, 4, SUN, HAT_NONE, MOOD_HAPPY, {"Andra advent!", "Second Advent!"}, {"Tänd två ljus!", "Light two candles!"}, {}},
    {ON_OR_AFTER, 12, 11, SUN, HAT_NONE, MOOD_HAPPY, {"Tredje advent!", "Third Advent!"}, {"Tänd tre ljus!", "Light three candles!"}, {}},
    {ON_OR_AFTER, 12, 18, SUN, HAT_NONE, MOOD_HAPPY, {"Fjärde advent!", "Fourth Advent!"}, {"Tänd fyra ljus!", "Light four candles!"}, {}},
};

bool isOn(const Day &d, int year, long n)
{
    switch (d.rule)
    {
    case FIXED: return dayNumber(year, d.a, d.b) == n;
    case ON_OR_AFTER: return onOrAfter(year, d.a, d.b, d.c) == n;
    case EASTER:
    {
        int m, day;
        easterSunday(year, &m, &day);
        return dayNumber(year, m, day) + d.a == n;
    }
    }
    return false;
}

bool birthdayOn(const Birthday &b, int year, int month, int day)
{
    // Born on 29 February: the 28th in years without one.
    int d = b.month == 2 && b.day == 29 && !leapYear(year) ? 28 : b.day;
    return b.month == month && d == day;
}

bool sameName(const char *a, const char *b)
{
    for (; *a && *b; a++, b++)
        if ((*a | 0x20) != (*b | 0x20))
            return false;
    return *a == *b;
}

void add(SpecialToday *out, const char *text)
{
    if (text && out->lines < MAX_DAY_LINES)
        snprintf(out->line[out->lines++], sizeof(out->line[0]), "%s", text);
}
} // namespace

void easterSunday(int year, int *month, int *day)
{
    // The anonymous Gregorian algorithm.
    int a = year % 19, b = year / 100, c = year % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - d - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
    int m = (a + 11 * h + 22 * l) / 451;
    *month = (h + l - 7 * m + 114) / 31;
    *day = (h + l - 7 * m + 114) % 31 + 1;
}

void specialDay(int year, int month, int day, uint8_t lang, const Birthday *birthdays, int count, const char *self,
                SpecialToday *out, const NameDay *nameDays)
{
    memset(out, 0, sizeof(*out));
    int en = lang == 1;
    long today = dayNumber(year, month, day);
    char s[64];

    // Birthdays: everyone is congratulated before anything more is said.
    for (int i = 0; i < count; i++)
        if (birthdayOn(birthdays[i], year, month, day))
        {
            if (self && sameName(self, birthdays[i].name))
                snprintf(s, sizeof(s), "%s", en ? "It's my birthday!" : "Jag fyller år i dag!");
            else
                snprintf(s, sizeof(s), en ? "Happy birthday %s!" : "Grattis %s!", birthdays[i].name);
            add(out, s);
            out->hat = HAT_PARTY;
            out->mood = MOOD_EXCITED;
        }
    bool birthday = out->lines > 0;
    for (int i = 0; i < count; i++)
    {
        int age = birthdays[i].year ? year - birthdays[i].year : 0;
        if (age <= 0 || age > 120 || !birthdayOn(birthdays[i], year, month, day))
            continue;
        if (self && sameName(self, birthdays[i].name))
            snprintf(s, sizeof(s), en ? "I'm %d today!" : "Jag blir %d år!", age);
        else
            snprintf(s, sizeof(s), en ? "%s is %d today!" : "%s fyller %d år!", birthdays[i].name, age);
        capitalizeFirst(s); // "farmor Åsa" starts the sentence here
        add(out, s);
    }
    if (birthday)
        add(out, en ? "Hip hip hooray!" : "Hurra, hurra, hurra!");

    // Name days, without a hat.
    for (int i = 0; nameDays && i < count; i++)
    {
        if (nameDays[i].month != month || nameDays[i].day != day)
            continue;
        if (!out->lines)
            out->mood = MOOD_HAPPY;
        const bool own = self && sameName(self, birthdays[i].name);
        if (own)
            snprintf(s, sizeof(s), "%s", en ? "It's my name day!" : "Jag har namnsdag i dag!");
        else
            snprintf(s, sizeof(s), en ? "It's %s's name day!" : "%s har namnsdag!", birthdays[i].name);
        capitalizeFirst(s);
        add(out, s);
        if (own)
            continue;
        // (with the name: whoever is looking may be somebody else)
        snprintf(s, sizeof(s), en ? "Happy name day %s!" : "Grattis %s!", birthdays[i].name);
        add(out, s);
    }

    // Holidays.
    for (const Day &d : DAYS)
        if (isOn(d, year, today))
        {
            if (!out->lines)
                out->mood = d.mood;
            if (out->hat == HAT_NONE)
                out->hat = d.hat;
            add(out, d.say[en]);
            add(out, d.more[en]);
        }

    // Tomorrow.
    int y, m, dd;
    fromDayNumber(today + 1, &y, &m, &dd);
    bool ordinary = !out->lines;
    for (int i = 0; i < count; i++)
        if (birthdayOn(birthdays[i], y, m, dd))
        {
            if (self && sameName(self, birthdays[i].name))
                snprintf(s, sizeof(s), "%s", en ? "My birthday is tomorrow!" : "I morgon fyller jag år!");
            else
                snprintf(s, sizeof(s), en ? "%s's birthday is tomorrow!" : "I morgon fyller %s år!", birthdays[i].name);
            capitalizeFirst(s);
            add(out, s);
        }
    for (const Day &d : DAYS)
        if (d.before[en] && isOn(d, y, today + 1))
            add(out, d.before[en]);
    if (ordinary)
        out->mood = MOOD_HAPPY;
}

bool parseBirthday(const char *text, Birthday *out)
{
    while (*text == ' ')
        text++;
    const char *date = strrchr(text, ' ');
    if (!date)
        return false;
    int len = date - text;
    while (len > 0 && text[len - 1] == ' ')
        len--;
    int y = 0, m = 0, d = 0, end = 0;
    if (!(sscanf(date, " %4d-%2d-%2d%n", &y, &m, &d, &end) == 3 && !date[end]))
    {
        y = 0, end = 0;
        if (!(sscanf(date, " %2d-%2d%n", &m, &d, &end) == 2 && !date[end]))
            return false;
    }
    static const uint8_t LENGTHS[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (len < 1 || len >= (int)sizeof(out->name) || m < 1 || m > 12 || d < 1 || d > LENGTHS[m - 1] ||
        (y && (y < 1900 || y > 2099 || (m == 2 && d == 29 && !leapYear(y)))))
        return false;
    for (int i = 0; i < len; i++)
        if (text[i] == ';' || text[i] == ',') // (they separate the saved list)
            return false;
    memset(out, 0, sizeof(*out));
    memcpy(out->name, text, len);
    out->year = y, out->month = m, out->day = d;
    return true;
}
