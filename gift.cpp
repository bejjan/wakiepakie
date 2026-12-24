// In its box, as a present (see gift.h).

#include "app.h"
#include "gift.h"
#include "moved.h"
#include "pixel_panel.h"
#include "power.h"
#include "screens.h"
#include "show_pages.h"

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

// ---- The bell ------------------------------------------------------------------

// Far enough: it needn't be dragged into the corner.
static const int FAR = GIFT_WAY * 3 / 4;
// The touch screen can lose a finger for a moment on battery: the bell waits where it is, and a finger
// that comes back goes on from there.
static const unsigned long WAITS_MS = 1200;

static bool held = false; // or waiting for the finger to come back
static bool itsFinger = false; // the last one to come down took hold of the bell, not something else
static int bell = 0, drawnBell = 0;
static int fingerFrom = 0; // where the finger would be with the bell at 0, in px
static unsigned long lostAt = 0;

int giftBell()
{
    return bell;
}

bool giftHeld()
{
    return held;
}

void giftTouched(uint16_t x, uint16_t y)
{
    const int SLOP = 24; // px around it
    const int left = (GIFT_TRACK_X + 2 + bell) * 3;
    const bool onTrack = y >= GIFT_TRACK_Y * 3 - SLOP;
    if (!onTrack || x > left + GIFT_BELL * 3 + SLOP + (held ? 150 : 0) || (held && x + 150 < left))
    {
        itsFinger = false;
        return;
    }
    itsFinger = true;
    fingerFrom = x - bell * 3;
    lostAt = 0;
    if (held)
        return;
    held = true;
    drawnBell = bell = 0;
    drawScreen(false);
}

static void bellTick()
{
    if (!held)
        return;
    if (screen != SCR_GIFT)
    {
        held = false;
        bell = 0;
        return;
    }
    const bool down = itsFinger && touchIsDown();
    if (itsFinger && (down || !lostAt)) // (where it lifted, too)
    {
        uint16_t x, y;
        fingerAt(&x, &y);
        bell = constrain((x - fingerFrom) / 3, 0, GIFT_WAY);
    }
    if (bell >= FAR)
    {
        held = false;
        bell = 0;
        setupUnwrap();
        return;
    }
    if (down)
        lostAt = 0;
    else if (!lostAt)
        lostAt = millis() | 1;
    else if (millis() - lostAt > WAITS_MS)
    {
        held = false;
        bell = 0;
        drawScreen(true); // back, and in its grays again
        return;
    }
    if (abs(bell - drawnBell) >= 4)
    {
        drawnBell = bell;
        pxMoreSoon();
        drawScreen(false);
    }
}

void giftTick()
{
    static bool here = false;
    bellTick();
    if (screen != SCR_GIFT)
    {
        if (here && powerTouchOff())
            powerTouch(true);
        here = false;
        return;
    }
    // Something that has pressed on the screen for this long is the wrapping, not a finger.
    const bool finger = touchIsDown() && millis() - touchedAt < LISTEN_MS;
    if (!here || !powerOnBattery() || finger)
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
    if (idle && !held && powerOnBattery())
        powerNap(listening() ? listenUntil - millis() : LOOK_AGAIN_MS);
}
