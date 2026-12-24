// In its box, as a present (see gift.h).

#include "app.h"
#include "gift.h"
#include "moved.h"
#include "power.h"
#include "screens.h"

static const unsigned long LISTEN_MS = 60000; // for a tap, after the last movement
static const unsigned long LOOK_AGAIN_MS = 60 * 60000UL; // in case the sensor's signal was lost

static unsigned long listenUntil = 0;

static bool listening()
{
    return (long)(listenUntil - millis()) > 0;
}

void giftPreview()
{
    setupDone = false;
    setupRehearse();
    goTo(SCR_GIFT, true);
}

void giftMoved()
{
    listenUntil = millis() + LISTEN_MS;
    if (powerTouchOff())
    {
        Serial.printf("[%lu] Gift: moved, touch on\n", millis());
        powerTouch(true);
    }
}

void giftTick()
{
    static bool here = false;
    if (screen != SCR_GIFT)
    {
        if (here && powerTouchOff())
            powerTouch(true);
        here = false;
        return;
    }
    if (!here || !powerOnBattery() || touchIsDown())
    {
        here = true;
        giftMoved(); // on the cable it's always on
    }
    else if (!powerTouchOff() && !listening() && moveSettled()) // (without a working sensor it stays on)
    {
        Serial.printf("[%lu] Gift: still, touch off\n", millis());
        powerTouch(false);
    }
}

void giftSleep(bool idle)
{
    if (idle && powerOnBattery())
        powerNap(listening() ? listenUntil - millis() : LOOK_AGAIN_MS);
}
