#include "sun.h"

#include <math.h>

static const double PI_D = 3.14159265358979323846;
static double rad(double d) { return d * PI_D / 180; }
static double deg(double r) { return r * 180 / PI_D; }

static bool leapYear(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

static int dayOfYear(int y, int m, int d)
{
    static const int before[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
    return before[m - 1] + d + (m > 2 && leapYear(y) ? 1 : 0);
}

// Day of the week, 0 = Sunday.
static int weekday(int y, int m, int d)
{
    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3)
        y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static int lastSunday(int y, int m)
{
    int last = m == 3 || m == 10 ? 31 : 30;
    return last - weekday(y, m, last);
}

int swedishUtcOffset(int year, int month, int day, int utcMinute)
{
    // Summer time: from 01:00 UTC on the last Sunday of March to 01:00 UTC on
    // the last Sunday of October.
    if (month < 3 || month > 10)
        return 60;
    if (month > 3 && month < 10)
        return 120;
    int sunday = lastSunday(year, month);
    bool afterSwitch = day > sunday || (day == sunday && utcMinute >= 60);
    return month == 3 ? (afterSwitch ? 120 : 60) : (afterSwitch ? 60 : 120);
}

SunTimes sunTimes(int year, int month, int day, double latitude, double longitude)
{
    SunTimes t = {false, false, false, 0, 0};
    int n = dayOfYear(year, month, day);
    double days = leapYear(year) ? 366 : 365;
    double g = 2 * PI_D / days * (n - 1); // fractional year (at noon would add 0.5; minutes don't care)

    double eqTime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g) - 0.014615 * cos(2 * g) -
                              0.040849 * sin(2 * g));
    double decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g) - 0.006758 * cos(2 * g) +
                  0.000907 * sin(2 * g) - 0.002697 * cos(3 * g) + 0.00148 * sin(3 * g);

    double lat = rad(latitude);
    double cosH = (cos(rad(90.833)) - sin(lat) * sin(decl)) / (cos(lat) * cos(decl));
    if (cosH > 1 || cosH < -1)
    {
        t.alwaysUp = cosH < -1; // midnight sun; cosH > 1 is polar night
        return t;               // either way, no sunrise or sunset today
    }

    double h = deg(acos(cosH));
    double noon = 720 - 4 * longitude - eqTime; // UTC minutes
    double rise = noon - 4 * h, set = noon + 4 * h;
    int riseUtc = (int)lround(rise), setUtc = (int)lround(set);
    t.hasRise = t.hasSet = true;
    t.riseMinute = ((riseUtc + swedishUtcOffset(year, month, day, riseUtc)) % 1440 + 1440) % 1440;
    t.setMinute = ((setUtc + swedishUtcOffset(year, month, day, setUtc)) % 1440 + 1440) % 1440;
    return t;
}

const City CITIES[] = {
    {"Stockholm", 59.33f, 18.07f}, {"Göteborg", 57.71f, 11.97f}, {"Malmö", 55.60f, 13.00f}, {"Uppsala", 59.86f, 17.64f},
    {"Umeå", 63.83f, 20.26f},      {"Luleå", 65.58f, 22.15f},   {"Kiruna", 67.86f, 20.23f},
};
const int CITY_COUNT = sizeof(CITIES) / sizeof(CITIES[0]);
