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
#include "wave.h"

static const int NEAR_ABOVE = 12, GONE_BELOW = 6; // above the resting level; noise is about +-3
static const unsigned long LOOK_EVERY_MS = 50;
static const unsigned long HOLD_MS = 2000;            // on after the hand has gone, before the fade
static const unsigned long ABSORB_AFTER_MS = 10000;   // "near" this long: it's not a hand
static const unsigned long STILL_MS = 2000;           // this long since it moved: what's next to it now is where it stands
static const float FOLLOW = 0.03f;                    // how fast the resting level follows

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
    lastLook = millis();
    if (!proxWatching())
    {
        proxWatch(255); // first: start the engine; the resting level comes from the next readings
        return;
    }
    int v = proxNow();
    if (woke)
        proxClearWake();
    if (v < 0)
        return;
    lastReading = v;
    if (rest < 0)
        rest = v;
    unsigned long now = millis();
    if (moveJustNoticed(STILL_MS)) // laid down on its side, the table is no hand (and moving it lights it up anyway)
    {
        near = false;
        rest = v;
    }
    else if (!near)
    {
        if (v > rest + NEAR_ABOVE)
        {
            near = true;
            nearSince = now;
        }
        else
            rest += FOLLOW * (v - rest);
    }
    else if (v < rest + GONE_BELOW)
        near = false;
    else if (now - nearSince > ABSORB_AFTER_MS)
    {
        Serial.printf("Wave: something stays by the sensor (%d): that's the new resting level\n", v);
        rest = v;
        near = false;
    }
    if (near)
    {
        softLightFor(HOLD_MS); // held while the hand stays
        nightFaceWake();
    }
    // Wake (and on battery, wake the clock) a little above the resting level.
    proxWatch((uint8_t)min(255, (int)lroundf(rest) + NEAR_ABOVE));
}

void wavePrint()
{
    Serial.printf("Wave: %s; resting %.1f, reading %d, %s\n", waveLight ? "on" : "off", rest, lastReading,
                  near ? "hand near" : "nothing near");
}
