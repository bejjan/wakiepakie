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
    int riseMinute;       // local minute of the day, 0-1439
    int setMinute;
};

SunTimes sunTimes(int year, int month, int day, double latitude, double longitude);

// Minutes to add to UTC for Swedish local time on that date at that UTC minute
// (60 in winter, 120 in summer).
int swedishUtcOffset(int year, int month, int day, int utcMinute);

// Default location: Stockholm.
static const double DEFAULT_LATITUDE = 59.33, DEFAULT_LONGITUDE = 18.07;
