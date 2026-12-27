// Host test for sunrise/sunset:
//   c++ -std=c++17 -iquote src test/sun_test.cpp src/sun.cpp -o build/sun_test && build/sun_test
// Reference times from the design brief (sunrise equation) and published tables.
#include "sun.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static int hm(int h, int m) { return h * 60 + m; }

static void expect(const char *what, int y, int mo, int d, double lat, double lon, int rise, int set)
{
    SunTimes t = sunTimes(y, mo, d, lat, lon);
    printf("%-22s rise %02d:%02d set %02d:%02d (want %02d:%02d / %02d:%02d)\n", what, t.riseMinute / 60,
           t.riseMinute % 60, t.setMinute / 60, t.setMinute % 60, rise / 60, rise % 60, set / 60, set % 60);
    assert(t.hasRise && t.hasSet);
    assert(abs(t.riseMinute - rise) <= 2 && abs(t.setMinute - set) <= 2);
}

int main()
{
    expect("Stockholm 21 Dec", 2026, 12, 21, 59.33, 18.07, hm(8, 43), hm(14, 48));
    expect("Stockholm midsummer", 2026, 6, 21, 59.33, 18.07, hm(3, 30), hm(22, 7));
    expect("Stockholm 28 Nov", 2026, 11, 28, 59.33, 18.07, hm(8, 10), hm(15, 1));
    expect("Malmö 28 Nov", 2026, 11, 28, 55.60, 13.00, hm(8, 6), hm(15, 45));
    expect("Kiruna 28 Nov", 2026, 11, 28, 67.86, 20.23, hm(9, 49), hm(13, 4));

    SunTimes polar = sunTimes(2026, 12, 21, 67.86, 20.23);
    printf("Kiruna 21 Dec: %s\n", polar.hasRise || polar.hasSet ? "has sun events" : "polar night, no icons");
    assert(!polar.hasRise && !polar.hasSet);
    SunTimes midnightSun = sunTimes(2026, 6, 21, 67.86, 20.23);
    assert(!midnightSun.hasRise && !midnightSun.hasSet && midnightSun.alwaysUp);
    assert(!polar.alwaysUp);
    assert(CITY_COUNT == 7);

    // Summer time: 2026 switches on 29 Mar and 25 Oct at 01:00 UTC.
    assert(swedishUtcOffset(2026, 3, 29, 59) == 60 && swedishUtcOffset(2026, 3, 29, 60) == 120);
    assert(swedishUtcOffset(2026, 10, 25, 59) == 120 && swedishUtcOffset(2026, 10, 25, 60) == 60);
    assert(swedishUtcOffset(2026, 1, 15, 600) == 60 && swedishUtcOffset(2026, 7, 15, 600) == 120);
    printf("sun tests passed\n");
}
