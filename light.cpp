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

static void show(int l)
{
    if (l == level)
        return;
    // The brightness first: switched on, it shines as brightly as it was last told to.
    display.frontlight.setBrightness(l);
    if (!l || !level)
        display.frontlight.setState(l > 0);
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

// A game keeps it on for as long as it's open: five minutes without a tap (screensTick()). (Shaking keeps
// "Klä på" open for longer, but in a bag that mustn't keep the light on.)
static bool held()
{
    return touchIsDown() || (gameScreen(screen) && millis() - touchedAt < 5 * 60000UL);
}

void lightTick()
{
    if (screen == SCR_GIFT) // in its box: dark
    {
        show(0);
        lightTaken();
        return;
    }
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
