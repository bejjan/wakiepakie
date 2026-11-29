// The Kompis weather skies (design Update 41): a 4x4 Bayer sky with the
// design's weather sprites placed on it. The sprites and layouts come from
// art/weather_sprites/ (Figma section 10 and the "sky · <mood>" frames),
// turned into art/weather_skies_gen.h by tools/skygen.py, so a new layout or
// sprite from the design needs no change here. Final coordinates (600 x 600).

#include "screens.h"
#include "weather.h"
#include "runs.h"

#include "art/weather_skies_gen.h"

#include <time.h>

namespace
{
// Days since 1970 by the clock's date, so a mood with several layouts shows the
// same one all day and the next one tomorrow.
long dayNumber()
{
    display.rtc.getRtcData();
    struct tm d = {};
    d.tm_year = display.rtc.getYear() - 1900;
    d.tm_mon = display.rtc.getMonth() - 1;
    d.tm_mday = display.rtc.getDay();
    d.tm_hour = 12; // away from any daylight-saving edge
    time_t t = mktime(&d);
    return t < 0 ? 0 : (long)(t / 86400);
}

const sky::Layout *pickLayout(WeatherMood m)
{
    int first = -1, count = 0;
    for (int i = 0; i < sky::LAYOUT_COUNT; i++)
        if (sky::LAYOUTS[i].mood == m)
        {
            if (first < 0)
                first = i;
            count++;
        }
    if (!count)
        return nullptr;
    return &sky::LAYOUTS[first + (count > 1 ? dayNumber() % count : 0)];
}
} // namespace

void drawWeatherSky(WeatherMood m)
{
    const sky::Layout *l = m == WEATHER_NONE ? nullptr : pickLayout(m);
    if (!l)
        return;
    LayoutOff off;
    fillDither(0, 0, 600, 600, l->ink);
    for (int i = 0; i < l->count; i++)
    {
        const sky::Item &it = l->items[i];
        const sky::Sprite &s = sky::SPRITES[it.sprite];
        drawRuns(s.runs, s.w, s.h, it.x, it.y, 1, WHITE, BLACK);
    }
}
