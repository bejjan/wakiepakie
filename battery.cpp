#include "battery.h"

#include "app.h"
#include "art/images_packed.h" // the battery, run-length (tools/packimages.py)
#include "power.h"
#include "runs.h"

#include <Preferences.h>

// The 4TEMPERA's battery; the gauge uses it to compute the state of charge.
static const uint16_t BATTERY_CAPACITY_MAH = 1200;
static const unsigned long POLL_MS = 60000;
static const int HYSTERESIS_PCT = 2; // so the segments don't flicker at a boundary

static bool present = false;
static BatteryIcon icon = BATTERY_NONE;
static unsigned long lastPoll = 0;
static bool polledOnce = false;

// Powers up the gauge and checks it answers. It can be missing at boot (no
// battery yet, or still powering up), so batteryPoll() keeps trying.
static bool findGauge()
{
    display.i2cLock();
    display.wakePeripheral(INKPLATE_FUEL_GAUGE);
    display.i2cUnlock();
    delay(30); // let it power up before the first I2C transaction
    display.i2cLock();
    bool found = display.battery.begin();
    // Only when it differs: writing the capacity makes the gauge restart its
    // estimate, and it reports 0 % for a while afterwards.
    if (found && display.battery.capacity(DESIGN) != BATTERY_CAPACITY_MAH)
        display.battery.setCapacity(BATTERY_CAPACITY_MAH);
    display.i2cUnlock();
    return found;
}

void batteryBegin()
{
    present = findGauge();
    Serial.printf("Battery gauge: %s\n", present ? "found" : "not found (will keep looking)");
    batteryPoll();
}

static BatteryIcon levelFor(int soc, BatteryIcon previous)
{
    if (soc <= 10)
        return BATTERY_LOW;
    int segments = (soc + 24) / 25; // round up: 1-25 % is one segment
    // Hysteresis: stay on the previous level until soc is clearly past the boundary.
    if (previous >= BATTERY_1 && previous <= BATTERY_4)
    {
        int prev = previous - BATTERY_1 + 1;
        if (segments == prev + 1 && soc <= prev * 25 + HYSTERESIS_PCT)
            segments = prev;
        else if (segments == prev - 1 && soc > (prev - 1) * 25 - HYSTERESIS_PCT)
            segments = prev;
    }
    return (BatteryIcon)(BATTERY_1 + constrain(segments, 1, 4) - 1);
}

bool batteryPoll()
{
    static bool wasOnBattery = false;
    if (polledOnce && millis() - lastPoll < POLL_MS && powerOnBattery() == wasOnBattery)
        return false;
    polledOnce = true;
    wasOnBattery = powerOnBattery();
    lastPoll = millis();
    BatteryIcon next = BATTERY_NONE;
    if (!present && (present = findGauge()))
        Serial.println("Battery gauge: found");
    if (present)
    {
        display.i2cLock();
        int soc = display.battery.soc();
        int mv = display.battery.voltage();
        int ma = display.battery.current(AVG);
        display.i2cUnlock();
        // The same rule as power.cpp's: 0 mA (a full cell on USB, or asleep) says nothing new.
        bool plugged = ma > 0 || (ma == 0 && !powerOnBattery());
        if (mv < 2500)
            next = BATTERY_NONE; // no cell connected
        else if (plugged)
            next = BATTERY_PLUGGED;
        else if (soc == 0 && mv > 3600)
        {
            // Not a real reading (a full-voltage battery at 0 %): the gauge is
            // still working out its estimate. Keep the icon, look again soon.
            lastPoll = millis() - POLL_MS + 5000;
            return false;
        }
        else
            next = levelFor(soc, icon);
    }
    bool changed = next != icon;
    icon = next;
    return changed;
}

BatteryIcon batteryIcon()
{
    return icon;
}

void drawBatteryIcon(int16_t x, int16_t y, BatteryIcon state, uint16_t ink, uint16_t paper)
{
    if (layoutOn())
    {
        LayoutOff off;
        drawBatteryIcon(lay(x), lay(y), state, ink, paper);
        return;
    }
    // The Figma "Battery" component (art/battery.h), 56x31, transparent around the ink.
    (void)paper;
    const uint8_t *bits = nullptr;
    switch (state)
    {
    case BATTERY_1: bits = battery_25; break;
    case BATTERY_2: bits = battery_50; break;
    case BATTERY_3: bits = battery_75; break;
    case BATTERY_4: bits = battery_100; break;
    case BATTERY_LOW: bits = battery_low; break;
    default: return; // no battery, or plugged in: no icon
    }
    drawRuns(bits, BATTERY_W, BATTERY_H, x, y, 1, -1, ink);
}

void batteryPrintStatus()
{
    if (!present)
    {
        Serial.println("Battery: no fuel gauge");
        return;
    }
    display.i2cLock();
    int soc = display.battery.soc(), mv = display.battery.voltage(), ma = display.battery.current(AVG);
    display.i2cUnlock();
    static const char *const NAMES[] = {"none", "plugged in (not shown)", "low", "1/4", "2/4", "3/4", "4/4"};
    Serial.printf("Battery: %d %%, %d mV, %d mA, icon %s\n", soc, mv, ma, NAMES[icon]);
}

// ---- Measuring the drain (serial "Q batt") ----------------------------------------
//
// While the clock runs on its battery (the gauge's average current is negative),
// it is sampled every 2 s and added up. The totals are saved every 30 s, so they
// survive the restart that plugging the USB cable back in can cause. "Q batt"
// prints them, "Q batt clear" starts over. The gauge averages over about a
// second, so short peaks (a redraw) are only partly caught.

struct Drain
{
    uint32_t samples;
    int32_t sumMa;
    int16_t minMa, maxMa; // most negative, least negative
    uint16_t mvFirst, mvLast;
    uint8_t socFirst, socLast;
};

static Drain drain;
static bool drainLoaded = false;
static unsigned long lastDrainSample = 0, lastDrainSave = 0;
static int lastMa = 0; // the last average current read, for power.cpp

int batteryLastMa()
{
    return lastMa;
}
static Preferences drainStore;

static void loadDrain()
{
    if (drainLoaded)
        return;
    drainLoaded = true;
    drainStore.begin("wakiebatt", false);
    if (drainStore.getBytes("drain", &drain, sizeof(drain)) != sizeof(drain))
        memset(&drain, 0, sizeof(drain));
}

void batteryDrainTick()
{
    if (!present || millis() - lastDrainSample < 2000)
        return;
    lastDrainSample = millis();
    display.i2cLock();
    int ma = display.battery.current(AVG), mv = display.battery.voltage(), soc = display.battery.soc();
    display.i2cUnlock();
    lastMa = mv < 2500 ? 0 : ma;
    if (ma >= 0 || mv < 2500)
        return; // charging, on USB, or no cell
    loadDrain();
    if (drain.samples == 0)
    {
        drain.minMa = drain.maxMa = ma;
        drain.mvFirst = mv;
        drain.socFirst = soc;
    }
    drain.samples++;
    drain.sumMa += ma;
    drain.minMa = min((int)drain.minMa, ma);
    drain.maxMa = max((int)drain.maxMa, ma);
    drain.mvLast = mv;
    drain.socLast = soc;
    if (millis() - lastDrainSave > 30000)
    {
        lastDrainSave = millis();
        drainStore.putBytes("drain", &drain, sizeof(drain));
    }
}

void batteryDrainPrint(bool clear)
{
    loadDrain();
    if (clear)
    {
        memset(&drain, 0, sizeof(drain));
        drainStore.putBytes("drain", &drain, sizeof(drain));
        Serial.println("Battery drain: cleared");
        return;
    }
    if (!drain.samples)
    {
        Serial.println("Battery drain: nothing measured on battery yet");
        return;
    }
    float avg = (float)drain.sumMa / drain.samples;
    Serial.printf("Battery drain: %lu samples (~%lu s on battery), average %.1f mA (from %d to %d mA), "
                  "%u -> %u mV, %u -> %u %%; %u mAh would last ~%.0f h\n",
                  (unsigned long)drain.samples, (unsigned long)drain.samples * 2, avg, drain.maxMa, drain.minMa,
                  drain.mvFirst, drain.mvLast, drain.socFirst, drain.socLast, BATTERY_CAPACITY_MAH,
                  avg < 0 ? BATTERY_CAPACITY_MAH / -avg : 0.0f);
}
