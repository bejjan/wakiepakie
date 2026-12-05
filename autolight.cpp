// Auto light (see autolight.h).

#include "app.h"
#include "autolight.h"
#include "power.h"
#include "proximity.h"
#include "screens.h"

#include <math.h>

static const unsigned long READ_EVERY_MS = 2000;
static const unsigned long START_AFTER_MS = 5000; // let the battery gauge say whether it's on USB first

// Front light level by the room's light (log10 of the 64x clear count): a
// gentle glow in the dark, the most in a dim room where e-paper is hardest to
// read, fading to off as the room gets bright. Linear between the points.
struct Point
{
    float logLight;
    uint8_t level;
};
static const Point CURVE[] = {{0.5f, 6}, {1.5f, 22}, {2.5f, 22}, {3.5f, 8}, {4.2f, 0}};
static const int POINTS = sizeof(CURVE) / sizeof(CURVE[0]);
static const uint8_t NIGHT_MAX = 6; // at night: never more than a glow

static float logLight = -1; // smoothed; -1 = no reading yet
static int lastRaw = -1;
static uint8_t level = 0;
static unsigned long lastRead = 0;

static uint8_t levelFor(float l)
{
    if (l <= CURVE[0].logLight)
        return CURVE[0].level;
    for (int i = 1; i < POINTS; i++)
        if (l <= CURVE[i].logLight)
        {
            float t = (l - CURVE[i - 1].logLight) / (CURVE[i].logLight - CURVE[i - 1].logLight);
            return lroundf(CURVE[i - 1].level + t * (CURVE[i].level - CURVE[i - 1].level));
        }
    return CURVE[POINTS - 1].level;
}

void autoLightTick()
{
    bool wanted = autoLight && !powerOnBattery() && millis() > START_AFTER_MS && !thereminActive();
    if (!wanted)
    {
        level = 0;
        return;
    }
    if (logLight >= 0 && millis() - lastRead < READ_EVERY_MS)
        return;
    lastRead = millis();
    lastRaw = lightRead();
    if (lastRaw < 0)
    {
        level = 0;
        return;
    }
    float l = log10f(lastRaw + 1.0f);
    logLight = logLight < 0 ? l : 0.7f * logLight + 0.3f * l;
    uint8_t want = levelFor(logLight);
    if (screen == SCR_NIGHT || screen == SCR_TOO_EARLY || dayPhase(nowMinuteOfDay()) == PHASE_NIGHT)
        want = min(want, NIGHT_MAX);
    if (abs((int)want - (int)level) >= 2 || (want == 0) != (level == 0))
        level = want; // a little hysteresis, so it doesn't creep up and down by one
}

uint8_t autoLightLevel()
{
    return level;
}

void autoLightPrint()
{
    Serial.printf("Auto light: %s%s; room %d (log %.2f), front light %u\n", autoLight ? "on" : "off",
                  powerOnBattery() ? " (on battery: off)" : "", lastRaw, logLight, level);
}
