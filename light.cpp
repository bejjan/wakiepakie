// The front light (see light.h).

#include "app.h"
#include "autolight.h"
#include "games.h"
#include "light.h"
#include "screens.h"

static const uint8_t DAY = 45, NIGHT = 18; // of 63: softer in the dark
static const unsigned long AT_ONCE_MS = 80, SOFT_MS = 800, SLOW_MS = 2500;
static const unsigned long STEP_MS = 10, LONGEST_STEP_MS = 40; // after something slow it goes on from where it was
static const unsigned long AUTO_STEP_MS = 80;                  // the auto light changes slowly: 0 to 22 in under two seconds

static int level = 0;           // what it shows now (0 = off)
static unsigned long until = 0; // up until then; 0 = resting at the auto light's level

static bool changing = false;
static int from = 0, to = 0;
static unsigned long changeMs = 0, changed = 0, lastStep = 0;

// One switch powers both the LEDs' driver and the chip that sets their brightness (an MCP47A1), whose
// output has to be high for them to be dim. Right after switching on it's still low, so the lamp
// begins with a flash. That's why it's switched on once and then stays on, at level 0, which is as
// dark as off. Only in its box, where the battery has to last, is it off.
static const unsigned long CHIP_WAKES_US = 4000;
static bool lampOn = false;

static void chipTold(uint8_t l)
{
    display.i2cLock();
    display.frontlight.setBrightness(l);
    display.i2cUnlock();
}

void frontlightOn(uint8_t l)
{
    if (lampOn)
    {
        chipTold(l);
        return;
    }
    display.i2cLock(); // (the buzzer's task writes to the same register)
    display.frontlight.setState(true);
    display.i2cUnlock();
    lampOn = true;
    const unsigned long start = micros();
    do
        chipTold(l); // it doesn't hear until it's awake
    while (micros() - start < CHIP_WAKES_US);
}

static void lampOff()
{
    if (!lampOn)
        return;
    display.i2cLock();
    display.frontlight.setState(false);
    display.i2cUnlock();
    lampOn = false;
}

static void show(int l)
{
    if (l == level)
        return;
    frontlightOn(l);
    level = l;
}

static void change(int target, unsigned long ms)
{
    from = level;
    to = target;
    changeMs = ms;
    changed = 0;
    lastStep = millis();
    changing = from != to;
    if (changing)
        Serial.printf("[%lu] Light: %d to %d in %lu ms\n", millis(), from, to, ms);
}

static void step()
{
    const unsigned long now = millis();
    if (now - lastStep < STEP_MS)
        return;
    changed += min(now - lastStep, LONGEST_STEP_MS);
    lastStep = now;
    if (changed >= changeMs)
    {
        changing = false;
        show(to);
        return;
    }
    // Slowest near the bottom, where the eye sees the steps the most; down is up backwards.
    const float t = (float)changed / changeMs;
    show(to > from ? from + lroundf((to - from) * t * t) : to + lroundf((from - to) * (1 - t) * (1 - t)));
}

static void light(unsigned long ms, unsigned long riseMs)
{
    if (showActive() || screen == SCR_GIFT)
        return; // the sunrise is in charge, or it's in its box
    const unsigned long end = max(millis() + ms, 1UL);
    if (!until || (long)(end - until) > 0)
        until = end;
    const int target = max(level, screen == SCR_NIGHT || screen == SCR_TOO_EARLY ? (int)NIGHT : (int)DAY);
    const bool rising = changing && to > from;
    if (rising && changeMs >= max(riseMs, SLOW_MS))
        return;
    if (riseMs > AT_ONCE_MS)
    {
        if (!rising || changeMs < riseMs)
            change(target, riseMs);
        return;
    }
    change(rising ? max(to, target) : target, AT_ONCE_MS);
    for (; changing; delay(STEP_MS)) // now: a redraw is likely to follow
        step();
}

void touchLight()
{
    light(TOUCH_LIGHT_MS, AT_ONCE_MS);
}

void touchLightFor(unsigned long ms)
{
    light(ms, AT_ONCE_MS);
}

void softLightFor(unsigned long ms)
{
    light(ms, SOFT_MS);
}

void slowLightFor(unsigned long ms)
{
    light(ms, SLOW_MS);
}

bool lightIsUp()
{
    return until;
}

bool lightChanging()
{
    return changing;
}

bool lightIsOn()
{
    return until || changing || level > 0;
}

void lightTaken()
{
    until = 0;
    changing = false;
    level = 0;
}

// A game keeps it on for longer after something has happened in it. A shake counts, too, but only for a
// while after a tap: in a bag it mustn't keep the light on. (The game stays open: screensTick().)
static bool held()
{
    static const unsigned long SHAKEN_ONLY_MS = 5 * 60000UL;
    return touchIsDown() || (gameScreen(screen) && millis() - lastInteraction < GAME_LIGHT_MS - TOUCH_LIGHT_MS &&
                             millis() - touchedAt < SHAKEN_ONLY_MS);
}

void lightTick()
{
    if (screen == SCR_GIFT) // in its box: dark
    {
        lampOff();
        lightTaken();
        return;
    }
    if (!lampOn)
        frontlightOn(0);
    if (showActive() || thereminActive())
    {
        lightTaken(); // they switch it off as they end
        return;
    }
    if (!setupDone) // on the whole way through, the phone pages included, and then the usual time
    {
        changing = false;
        show(DAY);
        until = millis() + TOUCH_LIGHT_MS;
        return;
    }
    if (held())
    {
        if (!until)
            touchLight(); // back in a game after an alarm
        else if ((long)(millis() + TOUCH_LIGHT_MS - until) > 0)
            until = millis() + TOUCH_LIGHT_MS;
    }
    const int base = autoLightLevel(); // where it rests (0 on battery)
    if (until && (long)(millis() - until) >= 0)
    {
        until = 0;
        if (level > base)
            change(base, SOFT_MS);
    }
    if (changing)
        step();
    else if (!until && level != base && millis() - lastStep >= AUTO_STEP_MS)
    {
        // The room changed, or it went on or off the cable.
        lastStep = millis();
        show(level + (level < base ? 1 : -1));
    }
}
