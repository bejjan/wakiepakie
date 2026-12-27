// Wave for light (see wave.h).
//
// The proximity reading with nothing there drifts (with the room, the
// temperature, what's next to the clock), so the resting level is followed
// slowly while no hand is there, and a hand is anything clearly above it. If
// something stays "near" for long (a toy put down next to it), that becomes the
// new resting level rather than keeping the light on and the clock awake.

#include "app.h"
#include "light.h"
#include "moved.h"
#include "proximity.h"
#include "screens.h"
#include "touch_log.h"
#include "wave.h"

static const int NEAR_ABOVE = 12, GONE_BELOW = 6;         // above the resting level; noise is about +-3
static const int NEAR_ABOVE_LOW = 5, GONE_BELOW_LOW = 3; // with the sensor turned down: both the hand and the noise are less
static const unsigned long LOOK_EVERY_MS = 50;
static const unsigned long HOLD_MS = 2000;            // on after the hand has gone, before the fade
static const unsigned long ABSORB_AFTER_MS = 10000;   // "near" this long: it's not a hand
static const unsigned long STILL_MS = 2000;           // this long since it moved: what's next to it now is where it stands
static const float FOLLOW = 0.03f;                    // how much the resting level follows, for every LOOK_EVERY_MS
static const int TOO_HIGH = 200, TOO_LOW = 5;         // a resting level that leaves a hand no room; and one where it could be more sensitive
static const unsigned long ADAPT_EVERY_MS = 30000;    // at most

static float rest = -1;
static bool near = false;
static unsigned long nearSince = 0, lastLook = 0;
static int lastReading = -1;

void waveTick()
{
    if (!waveLight || !setupDone || showActive() || thereminActive())
    {
        proxUnwatch();
        near = false;
        return;
    }
    bool woke = proxWakePending();
    if (!woke && millis() - lastLook < LOOK_EVERY_MS)
        return;
    const unsigned long since = millis() - lastLook;
    lastLook = millis();
    if (!proxWatching())
    {
        proxWatch(255); // first: start the engine; the resting level comes from the next readings
        return;
    }
    const int nearAbove = proxAdapted() ? NEAR_ABOVE_LOW : NEAR_ABOVE, goneBelow = proxAdapted() ? GONE_BELOW_LOW : GONE_BELOW;
    int v = proxNow();
    if (woke)
        proxClearWake();
    if (v < 0)
        return;
    lastReading = v;
    if (rest < 0)
        rest = v;
    unsigned long now = millis();
    if (moveJudging() && !near)
        return; // is it only the floor that shakes? If it's lifted, the light comes on more slowly
    if (moveJustNoticed(STILL_MS)) // laid down on its side, the table is no hand (and moving it lights it up anyway)
    {
        near = false;
        rest = v;
    }
    else if (!near)
    {
        if (v > rest + nearAbove)
        {
            near = true;
            nearSince = now;
            if (!lightIsUp())
                touchNote(NOTE_HAND, v, lroundf(rest));
        }
        else
            // On battery it only looks between naps, once a minute. The level has to follow for all that
            // time: else it lags behind until the drift looks like a hand, and the light comes on by itself.
            rest += (1 - powf(1 - FOLLOW, (float)since / LOOK_EVERY_MS)) * (v - rest);
    }
    else if (v < rest + goneBelow)
        near = false;
    else if (now - nearSince > ABSORB_AFTER_MS)
    {
        Serial.printf("Wave: something stays by the sensor (%d): that's the new resting level\n", v);
        rest = v;
        near = false;
    }
    // Something by the sensor (or a case around it) can fill its whole range. It's looked at again
    // when that has gone.
    static unsigned long adaptedAt = 0;
    if (!near && (rest > TOO_HIGH || (rest < TOO_LOW && proxAdapted())) && (!adaptedAt || now - adaptedAt > ADAPT_EVERY_MS))
    {
        adaptedAt = now;
        if (proxAdapt())
        {
            rest = -1; // from the next reading
            return;
        }
    }
    if (near)
    {
        softLightFor(HOLD_MS); // held while the hand stays
        nightFaceWake();
    }
    // Wake (and on battery, wake the clock) a little above the resting level.
    proxWatch((uint8_t)min(255, (int)lroundf(rest) + nearAbove));
}

void wavePrint()
{
    Serial.printf("Wave: %s; resting %.1f, reading %d, %s\n", waveLight ? "on" : "off", rest, lastReading,
                  near ? "hand near" : "nothing near");
}
