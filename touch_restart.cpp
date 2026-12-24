// (see touch_restart.h)

#include "app.h"
#include "moved.h"
#include "power.h"
#include "screens.h"
#include "touch_catch.h"
#include "touch_log.h"
#include "touch_restart.h"

static const unsigned long QUIET_MS = 1500;      // nobody touches or moves it
static const unsigned long WAIT_MAX_MS = 15000;  // carried around: do it anyway, as soon as no finger is felt
static const unsigned long TRY_AGAIN_MS = 5000;
static const unsigned long KEEP_AWAKE_MS = 30000; // if it doesn't answer it is tried on, but between naps

static unsigned long since = 0; // when the cable went in or out; 0: seen to

bool touchRestart()
{
    const unsigned long from = millis();
    for (int i = 0; i < 3; i++)
        if (display.touchscreen.init(true))
        {
            touchNote(NOTE_RESTART);
            Serial.printf("Touch: controller restarted, %lu ms\n", millis() - from);
            return true;
        }
    Serial.println("Touch: the controller didn't start again");
    return false;
}

bool touchRestartDue()
{
    return since && millis() - since < KEEP_AWAKE_MS;
}

void touchRestartTick()
{
    static int before = -1; // on battery: 0 or 1; -1 until it's known
    static unsigned long triedAt = 0;
    if (powerTouchOff()) // "Q sleep test" has switched it off
        return;
    const int battery = powerOnBattery();
    if (before < 0)
        before = battery;
    if (battery != before)
    {
        touchNote(battery ? NOTE_CABLE_OUT : NOTE_CABLE_IN);
        before = battery, since = millis() | 1, triedAt = 0;
    }
    if (!since || touchIsDown() || tapsWaiting() || (triedAt && millis() - triedAt < TRY_AGAIN_MS))
        return;
    const unsigned long now = millis();
    const bool quiet = now - lastInteraction > QUIET_MS && now - moveNoticedAt() > QUIET_MS;
    if (!quiet && now - since < WAIT_MAX_MS)
        return;
    triedAt = now | 1;
    if (touchRestart())
        since = 0;
}
