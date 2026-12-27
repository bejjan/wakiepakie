#include "greetings.h"

#include "app.h"
#include "screens.h"
#include "characters.h"
#include "name_days.h"
#include "scan.h"

#include <Preferences.h>
#include <string.h>

static Birthday birthdays[MAX_BIRTHDAYS];
static int birthdayCount = 0;
static NameDay given[MAX_BIRTHDAYS] = {};    // instead of the calendar's; month 0: the calendar's
static NameDay nameDays[MAX_BIRTHDAYS] = {}; // what it comes to

static int pretendYear = 0, pretendMonth = 0, pretendDay = 0; // 0: the real date
static SpecialToday today;
static long todayKey = -1; // what `today` was worked out for
static int tapLine = 0;

static void findNameDays()
{
    for (int i = 0; i < birthdayCount; i++)
    {
        nameDays[i] = given[i];
        if (!given[i].month)
            nameDayOf(birthdays[i].name, &nameDays[i].month, &nameDays[i].day);
    }
}

static void save()
{
    findNameDays();
    Preferences p;
    if (!p.begin("wakiedays", false))
        return;
    p.putBytes("birthdays", birthdays, birthdayCount * sizeof(Birthday));
    p.putBytes("namedays", given, birthdayCount * sizeof(NameDay));
    if (!birthdayCount)
        p.remove("birthdays"), p.remove("namedays");
    p.end();
}

void greetingsBegin()
{
    Preferences p;
    if (!p.begin("wakiedays", true))
        return; // none saved yet
    size_t bytes = p.isKey("birthdays") ? p.getBytes("birthdays", birthdays, sizeof(birthdays)) : 0;
    birthdayCount = bytes / sizeof(Birthday);
    for (int i = 0; i < birthdayCount; i++)
        birthdays[i].name[sizeof(birthdays[i].name) - 1] = 0;
    const size_t size = birthdayCount * sizeof(NameDay); // (another size is from before the list changed)
    if (size && p.isKey("namedays") && p.getBytesLength("namedays") == size)
        p.getBytes("namedays", given, size);
    p.end();
    findNameDays();
}

const SpecialToday &greetingToday()
{
    int y = pretendYear, m = pretendMonth, d = pretendDay;
    if (!y)
    {
        display.rtc.getRtcData();
        y = display.rtc.getYear(), m = display.rtc.getMonth(), d = display.rtc.getDay();
    }
    long key = (((long)y * 16 + m) * 32 + d) * 64 + character * 4 + language;
    if (key != todayKey)
    {
        todayKey = key;
        tapLine = 0;
        specialDay(y, m, d, language == LANG_EN ? 1 : 0, birthdays, birthdayCount, characterPerson(character), &today,
                   nameDays);
    }
    return today;
}

int greetingLine(bool tapped)
{
    return tapped && tapLine < greetingToday().lines ? tapLine : 0;
}

void greetingNext()
{
    int lines = greetingToday().lines;
    tapLine = lines ? (tapLine + 1) % lines : 0;
}

static void list()
{
    Serial.printf("Birthdays: %d\n", birthdayCount);
    for (int i = 0; i < birthdayCount; i++)
    {
        const Birthday &b = birthdays[i];
        if (b.year)
            Serial.printf("  %s %04d-%02d-%02d", b.name, b.year, b.month, b.day);
        else
            Serial.printf("  %s %02d-%02d", b.name, b.month, b.day);
        if (nameDays[i].month)
            Serial.printf(", name day %02d-%02d%s\n", nameDays[i].month, nameDays[i].day, given[i].month ? " (given)" : "");
        else
            Serial.println(", no name day");
    }
}

static int findName(const char *name)
{
    for (int i = 0; i < birthdayCount; i++)
        if (!strcasecmp(birthdays[i].name, name))
            return i;
    return -1;
}

bool greetingsCommand(char cmd, const char *arg)
{
    if (cmd == '+')
    {
        Birthday b;
        if (!*arg)
            ;
        else if (!parseBirthday(arg, &b))
            Serial.println("Use: + Name 2019-05-03 (or without the year: + Name 05-03)");
        else
        {
            int i = findName(b.name); // the same name again: a correction
            if (i < 0 && birthdayCount == MAX_BIRTHDAYS)
                Serial.println("The list is full");
            else
            {
                if (i < 0)
                    given[i = birthdayCount++] = {};
                birthdays[i] = b;
                save();
            }
        }
        list();
    }
    else if (cmd == '=')
    {
        Birthday b; // (its date is the name day)
        const bool date = parseBirthday(arg, &b);
        const int i = findName(date ? b.name : arg);
        if (i < 0)
            Serial.println("Use: = Name 05-12, or = Name for the calendar's; the name is one of these");
        else
        {
            given[i] = date ? NameDay{b.month, b.day} : NameDay{};
            save();
        }
        list();
    }
    else if (cmd == '-')
    {
        int i = findName(arg);
        if (i < 0)
            Serial.println("Use: - Name");
        else
        {
            memmove(&birthdays[i], &birthdays[i + 1], (birthdayCount - i - 1) * sizeof(Birthday));
            memmove(&given[i], &given[i + 1], (birthdayCount - i - 1) * sizeof(NameDay));
            birthdayCount--;
            save();
        }
        list();
    }
    else if (cmd == '#')
    {
        int y = 0, m = 0, d = 0;
        if (sscanf(arg, "%4d-%2d-%2d", &y, &m, &d) != 3)
        {
            y = 0;
            if (sscanf(arg, "%2d-%2d", &m, &d) == 2)
            {
                display.rtc.getRtcData();
                y = display.rtc.getYear();
            }
        }
        if (y < 2000 || y > 2099 || m < 1 || m > 12 || d < 1 || d > 31)
            y = m = d = 0;
        pretendYear = y, pretendMonth = m, pretendDay = d;
        const SpecialToday &t = greetingToday();
        Serial.printf("Special day%s: %d lines%s\n", y ? " (pretend date)" : "", t.lines, t.hat == HAT_PARTY ? ", party hat" : t.hat == HAT_SANTA ? ", Santa hat" : "");
        for (int i = 0; i < t.lines; i++)
            Serial.printf("  %s\n", t.line[i]);
    }
    else
        return false;
    todayKey = -1;
    return true;
}
