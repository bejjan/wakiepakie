// Sunrise and sunset, for the icons on the analog clock faces.
//
// The NOAA "sunrise equation" (solar elevation -0.833 degrees, which allows
// for refraction and the sun's radius), good to a minute or two. Times are
// local Swedish time (CET/CEST with EU summer-time rules).
//
// No Arduino dependencies, so it can be tested on the host (see test/).
#pragma once

struct SunTimes
{
    bool hasRise, hasSet; // false in polar night or midnight sun
    bool alwaysUp;        // midnight sun (no rise/set, the sun is up); polar night if neither and !alwaysUp
    int riseMinute;       // local minute of the day, 0-1439
    int setMinute;
};

SunTimes sunTimes(int year, int month, int day, double latitude, double longitude);

// Minutes to add to UTC for Swedish local time on that date at that UTC minute
// (60 in winter, 120 in summer).
int swedishUtcOffset(int year, int month, int day, int utcMinute);

// The places to choose from (design T8). The time zone is Sweden's for all.
struct City
{
    const char *name;
    float latitude, longitude;
};
extern const City CITIES[];
extern const int CITY_COUNT;
static const int DEFAULT_CITY = 0; // Stockholm
